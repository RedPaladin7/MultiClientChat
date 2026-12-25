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

void FrameDecoder::append(const std::uint8_t* data, std::size_t size) {
    if (size > 0) {
        buffer_.insert(buffer_.end(), data, data + size);
    }
}

std::optional<Frame> FrameDecoder::next() {
    if (buffer_.size() < 4) {
        return std::nullopt;
    }

    const std::uint32_t length =
        (static_cast<std::uint32_t>(buffer_[0]) << 24) |
        (static_cast<std::uint32_t>(buffer_[1]) << 16) |
        (static_cast<std::uint32_t>(buffer_[2]) << 8) |
        static_cast<std::uint32_t>(buffer_[3]);

    if (length < kMinFrameLength || length > kMaxFrameLength) {
        throw std::runtime_error("invalid frame length");
    }

    if (buffer_.size() < 5) {
        return std::nullopt;
    }

    const auto type = static_cast<MessageType>(buffer_[4]);
    switch (type) {
    case MessageType::Join:
    case MessageType::JoinOk:
    case MessageType::Chat:
    case MessageType::Broadcast:
    case MessageType::System:
    case MessageType::Error:
        break;
    default:
        throw std::runtime_error("invalid frame type");
    }

    const std::size_t frame_size = 4 + length;
    if (buffer_.size() < frame_size) {
        return std::nullopt;
    }

    Frame frame{type, std::string(buffer_.begin() + 5,
                                  buffer_.begin() + frame_size)};
    buffer_.erase(buffer_.begin(), buffer_.begin() + frame_size);
    return frame;
}

} // namespace chat
