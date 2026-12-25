#pragma once

#include "protocol.hpp"

#include <cstdint>
#include <vector>

namespace chat {

// Returns four big-endian length bytes, one type byte, then the payload.
// Throws std::length_error when the payload exceeds the protocol limit.
std::vector<std::uint8_t> encode(const Frame& frame);

} // namespace chat
