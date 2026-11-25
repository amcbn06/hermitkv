#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdio>
#include <string>
#include <optional>
#include <chrono>

#include "common/fd.h"
#include "common/line_reader.h"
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
    // 1. one line
    {
        SocketSetup ss;
        LineReader reader(ss.read_fd);
        ss.send("hello world!\n");
        CHECK(reader.read_line() == "hello world!");
    }

    // 2. two lines
    {
        SocketSetup ss;
        LineReader reader(ss.read_fd);
        ss.send("first line\nsecond line\n");
        CHECK(reader.read_line() == "first line");
        CHECK(reader.read_line() == "second line");
    }

    // 3. empty line
    {
        SocketSetup ss;
        LineReader reader(ss.read_fd);
        ss.send("\n");
        CHECK(reader.read_line() == "");
    }

    // 4. write_fd closes without writing any data
    {
        SocketSetup ss;
        LineReader reader(ss.read_fd);
        ss.write_fd.reset();
        CHECK(reader.read_line() == std::nullopt);
    }

    // 5. one line, then write_fd closes
    {
        SocketSetup ss;
        LineReader reader(ss.read_fd);
        ss.send("text\n");
        ss.write_fd.reset();
        CHECK(reader.read_line() == "text");
        CHECK(reader.read_line() == std::nullopt);
    }

    // 6. EOF mid-line
    {
        SocketSetup ss;
        LineReader reader(ss.read_fd);
        ss.send("abcd");
        ss.write_fd.reset();
        CHECK(reader.read_line() == std::nullopt);
    }

    // 7. line split across two writes
    {
        SocketSetup ss;
        pid_t pid = check(fork(), "fork");

        if (pid == 0) { // child branch, acts as writer
            ss.read_fd.reset();
            ss.send("this is a sp"); // send a piece of the message
            usleep(200000); // wait for 0.2s
            ss.send("lit message\n"); // send the rest of the message
            _exit(0);
        }
        else { // parent branch, acts as reader
            ss.write_fd.reset();
            auto start_time = std::chrono::steady_clock::now();
            LineReader reader(ss.read_fd);
            // this should wait until the writer sends its full message
            CHECK(reader.read_line() == "this is a split message");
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
