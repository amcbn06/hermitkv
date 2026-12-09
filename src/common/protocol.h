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
    Ttl = 0x05,
    Subscribe = 0x06,
    Unsubscribe = 0x07,
    Multi = 0x08,
    Exec = 0x09,
    Discard = 0x0A,
    Add = 0x0B,
    Update = 0x0C,
    Save = 0x0E,
    Info = 0x0F,
    Digest = 0x10,
    Promote = 0x11,
    // server replies
    Success = 0x80,
    Value = 0x81,
    NotFound = 0x82,
    Err = 0x83,
    KeysReply = 0x84,
    // 0x85 is reserved for QUEUED
    Pending = 0xFF // command recognised, not built yet; goes away when every command is built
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
