#include "frame_codec.hpp"

#include <cerrno>
#include <cstdint>
#include <iostream>
#include <arpa/inet.h>
#include <cstdio>
#include <stdexcept>
#include <sys/socket.h>
#include <unistd.h>
using namespace std;

namespace {

bool send_all(int socket_fd, const std::uint8_t* data, size_t length){
    size_t sent = 0;
    while(sent < length){
        const ssize_t count = send(socket_fd, data + sent, length - sent, MSG_NOSIGNAL);
        if(count > 0){
            sent += static_cast<size_t>(count);
        } else if(count == -1 && errno == EINTR){
            continue;
        } else {
            if(count == -1){
                perror("send");
            }
            return false;
        }
    }
    return true;
}

}

int main() {
    const int listening_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(listening_fd == -1){
        perror("socket");
        return 1;
    }
    const int reuse_address = 1;
    if(setsockopt(listening_fd, SOL_SOCKET, SO_REUSEADDR, &reuse_address, sizeof(reuse_address)) == -1){
        perror("setsocketopt");
        close(listening_fd);
        return 1;
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(5555);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if(bind(listening_fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == -1){
        perror("bind");
        close(listening_fd);
        return 1;
    }
    if(listen(listening_fd, 1) == -1){
        perror("listen");
        close(listening_fd);
        return 1;
    }
    puts("Waiting for one client on 127.0.0.1:5555...");
    const int client_fd = accept(listening_fd, nullptr, nullptr);
    if(client_fd == -1){
        perror("accept");
        close(listening_fd);
        return 1;
    }
    puts("Client connected....");
    std::uint8_t buffer[4096];
    chat::FrameDecoder decoder;
    int result = 0;
    while(true){
        const ssize_t count = recv(client_fd, buffer, sizeof(buffer), 0);
        if(count > 0){
            try {
                decoder.append(buffer, static_cast<size_t>(count));
                while (const auto frame = decoder.next()) {
                    const auto reply = chat::encode(*frame);
                    if (!send_all(client_fd, reply.data(), reply.size())) {
                        result = 1;
                        break;
                    }
                }
            } catch (const std::runtime_error& error) {
                cerr << "Protocol error: " << error.what() << '\n';
                result = 1;
            }
            if (result != 0) {
                break;
            }
        } else if(count == 0){
            puts("Client disconnected");
            break;
        } else if(errno != EINTR){
            perror("recv");
            result = 1;
            break;
        }
    }
    close(client_fd);
    close(listening_fd);
    return result;
}
