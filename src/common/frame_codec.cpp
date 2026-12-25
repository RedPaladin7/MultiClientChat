#include "frame_codec.hpp"

#include <stdexcept>

namespace chat {

std::vector<std::uint8_t> encode(const Frame& frame) {
    if (frame.payload.size() > kMaxFrameLength - kMinFrameLength) {
        throw std::length_error("frame payload exceeds 65535 bytes");
    }

    const auto length = static_cast<std::uint32_t>(
        kMinFrameLength + frame.payload.size());

    std::vector<std::uint8_t> bytes;
    bytes.reserve(4 + length);
    bytes.push_back(static_cast<std::uint8_t>(length >> 24));
    bytes.push_back(static_cast<std::uint8_t>(length >> 16));
    bytes.push_back(static_cast<std::uint8_t>(length >> 8));
    bytes.push_back(static_cast<std::uint8_t>(length));
    bytes.push_back(static_cast<std::uint8_t>(frame.type));

    for (unsigned char byte : frame.payload) {
        bytes.push_back(byte);
    }

    return bytes;
}

} // namespace chat
