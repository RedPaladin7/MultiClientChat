#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <string>

#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {

bool send_all(int socket_fd, const std::string& data) {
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

bool receive_exactly(int socket_fd, std::string& reply) {
    std::size_t received = 0;

    while (received < reply.size()) {
        const ssize_t count = recv(
            socket_fd, &reply[received], reply.size() - received, 0);

        if (count > 0) {
            received += static_cast<std::size_t>(count);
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
    int result = 0;

    while (std::getline(std::cin, line)) {
        line.push_back('\n');

        if (!send_all(server_fd, line)) {
            result = 1;
            break;
        }

        std::string reply(line.size(), '\0');
        if (!receive_exactly(server_fd, reply)) {
            result = 1;
            break;
        }

        std::cout << reply;
    }

    close(server_fd);
    return result;
}
