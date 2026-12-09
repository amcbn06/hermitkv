#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <chrono>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <string>

#include "common/fd.h"
#include "common/frame_reader.h"
#include "common/protocol.h"
#include "common/test.h"

struct SocketSetup {
    Fd read_fd, write_fd;
    SocketSetup() {
        int raw_fds[2];
        check(socketpair(AF_UNIX, SOCK_STREAM, 0, raw_fds), "socketpair");
        write_fd.reset(raw_fds[0]);
        read_fd.reset(raw_fds[1]);
    }
    void send(const std::string& message) {
        check(::send(write_fd.get(), message.c_str(), message.size(), MSG_NOSIGNAL), "send");
    }
};

int main() {
    const Message set{ MessageType::Set, { "message", "hello world\n" } };
    const Message get{ MessageType::Get, { "message" } };

    // 1. one frame
    {
        SocketSetup ss;
        FrameReader reader(ss.read_fd);
        ss.send(encode(set));
        CHECK(reader.read_message() == set);
    }

    // 2. two frames in one write
    {
        SocketSetup ss;
        FrameReader reader(ss.read_fd);
        ss.send(encode(set) + encode(get));
        CHECK(reader.read_message() == set);
        CHECK(reader.read_message() == get);
    }

    // 3. write_fd closes without writing any data
    {
        SocketSetup ss;
        FrameReader reader(ss.read_fd);
        ss.write_fd.reset();
        CHECK(reader.read_message() == std::nullopt);
    }

    // 4. one frame, then write_fd closes
    {
        SocketSetup ss;
        FrameReader reader(ss.read_fd);
        ss.send(encode(set));
        ss.write_fd.reset();
        CHECK(reader.read_message() == set);
        CHECK(reader.read_message() == std::nullopt);
    }

    // 5. EOF mid-frame
    {
        SocketSetup ss;
        FrameReader reader(ss.read_fd);
        std::string frame = encode(set);
        ss.send(frame.substr(0, frame.size() - 1));
        ss.write_fd.reset();
        CHECK(reader.read_message() == std::nullopt);
    }

    // 6. a bad length throws
    {
        SocketSetup ss;
        FrameReader reader(ss.read_fd);
        ss.send(std::string(4, '\0')); // length 0
        bool threw = false;
        try {
            reader.read_message();
        }
        catch (const std::runtime_error&) {
            threw = true;
        }
        CHECK(threw);
    }

    // 7. frame split across three writes, in the middle of the length and of the body
    {
        SocketSetup ss;
        pid_t pid = check(fork(), "fork");

        if (pid == 0) { // child branch, acts as writer
            ss.read_fd.reset();
            std::string frame = encode(set);
            ss.send(frame.substr(0, 2));
            usleep(100000); // wait for 0.1s
            ss.send(frame.substr(2, 10));
            usleep(100000);
            ss.send(frame.substr(12));
            _exit(0);
        }
        else { // parent branch, acts as reader
            ss.write_fd.reset();
            auto start_time = std::chrono::steady_clock::now();
            FrameReader reader(ss.read_fd);
            // this should wait until the writer sends the whole frame
            CHECK(reader.read_message() == set);
            auto end_time = std::chrono::steady_clock::now();
            double duration = std::chrono::duration<double>(end_time - start_time).count();
            CHECK(duration > 0.18); // prove it really waited
            waitpid(pid, nullptr, 0); // so the child doesn't become a zombie
        }
    }

    if (exit_code_() == 0) {
        fprintf(stdout, "%s: all ok\n", __FILE__);
    }
    return exit_code_();
}
