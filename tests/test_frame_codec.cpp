#include "frame_codec.hpp"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

bool check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
    }
    return condition;
}

bool is_frame(const std::optional<chat::Frame>& frame,
              chat::MessageType type,
              const std::string& payload) {
    return frame && frame->type == type && frame->payload == payload;
}

bool rejects(const std::vector<std::uint8_t>& bytes) {
    chat::FrameDecoder decoder;
    decoder.append(bytes.data(), bytes.size());
    try {
        decoder.next();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

} // namespace

int main() {
    const chat::Frame join{chat::MessageType::Join, "alice"};
    const std::vector<std::uint8_t> expected{
        0, 0, 0, 6, 1, 'a', 'l', 'i', 'c', 'e'};

    if (!check(chat::encode(join) == expected, "JOIN encoding is wrong")) {
        return 1;
    }

    chat::FrameDecoder whole;
    whole.append(expected.data(), expected.size());
    if (!check(is_frame(whole.next(), chat::MessageType::Join, "alice"),
               "whole frame was not decoded") ||
        !check(!whole.next(), "whole frame was returned twice")) {
        return 1;
    }

    chat::FrameDecoder split;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        split.append(&expected[i], 1);
        const auto frame = split.next();
        if (i + 1 < expected.size()) {
            if (!check(!frame, "incomplete frame was returned")) {
                return 1;
            }
        } else if (!check(is_frame(frame, chat::MessageType::Join, "alice"),
                          "split frame was not decoded")) {
            return 1;
        }
    }

    std::vector<std::uint8_t> combined = expected;
    const auto chat_bytes = chat::encode({chat::MessageType::Chat, "hello"});
    const auto ok_bytes = chat::encode({chat::MessageType::JoinOk, ""});
    combined.insert(combined.end(), chat_bytes.begin(), chat_bytes.end());
    combined.insert(combined.end(), ok_bytes.begin(), ok_bytes.end());
    chat::FrameDecoder packed;
    packed.append(combined.data(), combined.size());
    if (!check(is_frame(packed.next(), chat::MessageType::Join, "alice"),
               "first packed frame is wrong") ||
        !check(is_frame(packed.next(), chat::MessageType::Chat, "hello"),
               "second packed frame is wrong") ||
        !check(is_frame(packed.next(), chat::MessageType::JoinOk, ""),
               "third packed frame is wrong") ||
        !check(!packed.next(), "extra packed frame was returned")) {
        return 1;
    }

    if (!check(rejects({0, 0, 0, 0}), "length 0 was accepted") ||
        !check(rejects({0, 1, 0, 1}), "length 65537 was accepted") ||
        !check(rejects({0, 0, 0, 1, 7}), "unknown type was accepted")) {
        return 1;
    }

    const std::string largest_payload(65535, 'x');
    const auto largest = chat::encode({chat::MessageType::Chat,
                                       largest_payload});
    chat::FrameDecoder large_decoder;
    large_decoder.append(largest.data(), largest.size());
    if (!check(largest.size() == 65540 &&
                   is_frame(large_decoder.next(), chat::MessageType::Chat,
                            largest_payload),
               "largest allowed frame failed")) {
        return 1;
    }

    return 0;
}
