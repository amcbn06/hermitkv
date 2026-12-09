#pragma once
#include <sys/socket.h>
#include <optional>
#include <stdexcept>
#include <string>

#include "common/check.h"
#include "common/fd.h"
#include "common/protocol.h"

// Frame reader that splits a byte stream into messages
class FrameReader {
private:
    std::string buffer_;
    Fd& fd_;

public:
    explicit FrameReader(Fd& fd) : fd_(fd) {

    }

    // returns the next message, or nothing when the stream ends
    std::optional<Message> read_message() {
        while (true) {
            DecodeResult result = decode(buffer_);
            if (result.status == DecodeResult::Status::Complete) {
                // drop the bytes of this frame, keep any that follow
                buffer_.erase(0, result.consumed);
                return result.message;
            }
            if (result.status == DecodeResult::Status::Corrupted) {
                // the stream can't be trusted after a bad frame
                throw std::runtime_error("corrupted frame");
            }
            // incomplete frame, ingest more bytes
            char temp[4096];
            ssize_t received = check(recv(fd_.get(), temp, sizeof(temp), 0), "recv");
            if (received == 0) {
                // if the byte stream ended mid-frame, discard the remaining bytes
                return std::nullopt;
            }
            buffer_.append(temp, received);
        }
    }
};
