#include "frame_codec.hpp"

#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    const chat::Frame join{chat::MessageType::Join, "alice"};
    const std::vector<std::uint8_t> expected{
        0, 0, 0, 6, 1, 'a', 'l', 'i', 'c', 'e'};

    if (chat::encode(join) != expected) {
        std::cerr << "JOIN frame encoding differs from the protocol\n";
        return 1;
    }

    return 0;
}
