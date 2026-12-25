#pragma once

#include <cstdint>
#include <string>

namespace chat {

constexpr std::uint32_t kMinFrameLength = 1;
constexpr std::uint32_t kMaxFrameLength = 65536;

enum class MessageType : std::uint8_t {
    Join = 1,
    JoinOk = 2,
    Chat = 3,
    Broadcast = 4,
    System = 5,
    Error = 6,
};

struct Frame {
    MessageType type;
    std::string payload;
};

} // namespace chat
