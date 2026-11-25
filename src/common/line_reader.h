#pragma once
#include <sys/socket.h>
#include <string>
#include <optional>

#include "common/check.h"
#include "common/fd.h"

// Line reader that splits a byte stream into lines
class LineReader {
private:
    std::string buffer;
    Fd& fd_;

public:
    explicit LineReader(Fd& fd) : fd_(fd) {

    }
    std::optional<std::string> read_line() {
        std::size_t sep = buffer.find('\n');
        while (sep == std::string::npos) {
            // no newline found, ingest more bytes
            char temp[4096];
            ssize_t received = check(recv(fd_.get(), temp, sizeof(temp), 0), "recv");
            if (received == 0) {
                // if the byte stream ended and no newline was found, discard the remaining bytes
                return std::nullopt;
            }
            // append the newly read bytes
            sep = buffer.size();
            buffer.append(temp, received);
            // continue searching for a newline
            sep = buffer.find('\n', sep);
        }
        std::string line(buffer.begin(), buffer.begin() + sep);
        buffer.erase(0, sep + 1);
        return line;
    }
};
