#include "frame_codec.hpp"

#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {

bool send_all(int socket_fd, const std::vector<std::uint8_t>& data) {
    std::size_t sent = 0;

    while (sent < data.size()) {
        const ssize_t count = send(
            socket_fd, data.data() + sent, data.size() - sent, MSG_NOSIGNAL);

        if (count > 0) {
            sent += static_cast<std::size_t>(count);
        } else if (count == -1 && errno == EINTR) {
            continue;
        } else {
            if (count == -1) {
                std::perror("send");
            }
            return false;
        }
    }

    return true;
}

bool receive_frame(int socket_fd, chat::FrameDecoder& decoder,
                   chat::Frame& reply) {
    std::uint8_t buffer[4096];

    while (true) {
        try {
            if (const auto frame = decoder.next()) {
                reply = *frame;
                return true;
            }
        } catch (const std::runtime_error& error) {
            std::cerr << "Protocol error: " << error.what() << '\n';
            return false;
        }

        const ssize_t count = recv(socket_fd, buffer, sizeof(buffer), 0);
        if (count > 0) {
            decoder.append(buffer, static_cast<std::size_t>(count));
        } else if (count == 0) {
            std::cerr << "Server closed the connection.\n";
            return false;
        } else if (errno != EINTR) {
            std::perror("recv");
            return false;
        }
    }

    return true;
}

} // namespace

int main() {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* addresses = nullptr;
    const int lookup_result =
        getaddrinfo("127.0.0.1", "5555", &hints, &addresses);

    if (lookup_result != 0) {
        std::cerr << "getaddrinfo: " << gai_strerror(lookup_result) << '\n';
        return 1;
    }

    int server_fd = -1;
    for (addrinfo* address = addresses;
         address != nullptr;
         address = address->ai_next) {
        server_fd = socket(address->ai_family,
                           address->ai_socktype,
                           address->ai_protocol);

        if (server_fd == -1) {
            continue;
        }

        if (connect(server_fd, address->ai_addr, address->ai_addrlen) == 0) {
            break;
        }

        close(server_fd);
        server_fd = -1;
    }

    freeaddrinfo(addresses);

    if (server_fd == -1) {
        std::cerr << "Could not connect to 127.0.0.1:5555.\n";
        return 1;
    }

    std::cout << "Connected. Type a line and press Enter; "
                 "press Ctrl+D to quit.\n";

    std::string line;
    chat::FrameDecoder decoder;
    int result = 0;

    while (std::getline(std::cin, line)) {
        if (line.size() > chat::kMaxFrameLength - 1) {
            std::cerr << "Line is too long for one frame.\n";
            continue;
        }

        const auto bytes = chat::encode({chat::MessageType::Chat, line});
        if (!send_all(server_fd, bytes)) {
            result = 1;
            break;
        }

        chat::Frame reply{};
        if (!receive_frame(server_fd, decoder, reply)) {
            result = 1;
            break;
        }

        if (reply.type != chat::MessageType::Chat) {
            std::cerr << "Expected a CHAT frame from the server.\n";
            result = 1;
            break;
        }

        std::cout << reply.payload << '\n';
    }

    close(server_fd);
    return result;
}
