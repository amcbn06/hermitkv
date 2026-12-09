#pragma once
#include <cstdint>
#include <vector>
#include <string>

const uint32_t MAX_FRAME = 1 << 20;

enum class MessageType : uint8_t {
    // client commands
    Set = 0x01,
    Get = 0x02,
    Del = 0x03,
    Keys = 0x04,
    // server replies
    Success = 0x80,
    Value = 0x81,
    NotFound = 0x82,
    Err = 0x83,
    KeysReply = 0x84
};

struct Message {
    MessageType type;
    std::vector<std::string> args;

    bool operator==(const Message&) const = default;
};

std::string encode(const Message&);

struct DecodeResult {
    enum class Status {
        Complete,
        Incomplete,
        Corrupted
    } status = Status::Corrupted;
    Message message;
    size_t consumed = 0;
};

DecodeResult decode(const std::string&);
