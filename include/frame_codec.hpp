#pragma once

#include "protocol.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace chat {

// Returns four big-endian length bytes, one type byte, then the payload.
// Throws std::length_error when the payload exceeds the protocol limit.
std::vector<std::uint8_t> encode(const Frame& frame);

class FrameDecoder {
public:
    // Add bytes from a read. They may contain part of a frame or several frames.
    void append(const std::uint8_t* data, std::size_t size);

    // Returns one complete frame, or std::nullopt if more bytes are needed.
    // Throws std::runtime_error for an invalid length or message type.
    std::optional<Frame> next();

private:
    std::vector<std::uint8_t> buffer_;
};

} // namespace chat
