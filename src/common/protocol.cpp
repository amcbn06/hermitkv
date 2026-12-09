#include <stdexcept>

#include "common/protocol.h"

static void append_u32(std::string& bytes, uint32_t value) {
    for (int i = 3; i >= 0; --i) {
        uint8_t byte = value >> (i << 3);
        bytes += static_cast<char>(byte);
    }
}

static uint32_t extract_u32(const std::string& bytes, size_t offset) {
    uint32_t value = 0;
    for (size_t i = offset; i < offset + 4; ++i) {
        uint8_t byte = bytes[i];
        value = (value << 8) | byte;
    }
    return value;
}

std::string encode(const Message& message) {
    size_t body = 1; // the type
    for (const auto& arg : message.args) {
        body += 4 + arg.size(); // length + content
        if (body > MAX_FRAME) {
            throw std::length_error("body length exceeds MAX_FRAME");
        }
    }
    std::string bytes;
    bytes.reserve(4 + body);
    append_u32(bytes, body); // start with the body length
    bytes += static_cast<char>(message.type); // then the message type
    for (const auto& arg : message.args) {
        // for each argument begin with its length
        append_u32(bytes, arg.size());
        // then its value
        bytes += arg;
    }
    return bytes;
}

DecodeResult decode(const std::string& bytes) {
    DecodeResult result{}; // Corrupted by default
    if (bytes.size() < 4) {
        result.status = DecodeResult::Status::Incomplete;
        return result;
    }
    size_t body = extract_u32(bytes, 0);
    if (body == 0 || body > MAX_FRAME) {
        return result;
    }
    size_t length = 4 + body;
    if (bytes.size() < length) {
        result.status = DecodeResult::Status::Incomplete;
        return result;
    }
    // read the message type
    result.message.type = static_cast<MessageType>(bytes[4]);
    size_t pos = 5;
    while (pos < length) {
        if (length - pos < 4) { // less than 4 bytes, malformed
            return result;
        }
        size_t arg_len = extract_u32(bytes, pos);
        pos += 4;
        if (arg_len > length - pos) { // extracted len greater than remaining, malformed
            return result;
        }
        result.message.args.push_back(bytes.substr(pos, arg_len));
        pos += arg_len;
    }
    result.status = DecodeResult::Status::Complete;
    result.consumed = length;
    return result;
}
