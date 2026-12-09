#include <sys/socket.h>
#include <netdb.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <stdexcept>

#include "common/check.h"
#include "common/command.h"
#include "common/fd.h"
#include "common/frame_reader.h"

// exit codes: 0 success, value or keys; 1 NOT_FOUND; 2 ERR; 3 usage or connection error
const int EXIT_NOT_FOUND = 1;
const int EXIT_ERR = 2;
const int EXIT_CLIENT_ERROR = 3;

Fd connect_to(const char* host, const char* port) {
    addrinfo hints = {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* found = nullptr;
    int err = getaddrinfo(host, port, &hints, &found);
    if (err != 0) {
        throw std::runtime_error(std::string("getaddrinfo: ") + gai_strerror(err));
    }
    Fd fd;
    for (addrinfo* a = found; a != nullptr; a = a->ai_next) {
        fd.reset(socket(a->ai_family, a->ai_socktype, a->ai_protocol));
        if (fd.valid() && connect(fd.get(), a->ai_addr, a->ai_addrlen) == 0) {
            freeaddrinfo(found);
            return fd;
        }
        fd.reset();
    }
    freeaddrinfo(found);
    throw std::runtime_error("could not connect to " + std::string(host) + ":" + port);
}

void send_all(const Fd& fd, const std::string& bytes) {
    for (size_t sent = 0; sent < bytes.size(); ) {
        sent += (size_t)check(send(fd.get(), bytes.c_str() + sent, bytes.size() - sent, MSG_NOSIGNAL), "send");
    }
}

// prints the reply and returns the exit code
int show(const Message& reply) {
    auto line = [&](const char* name) {
        printf("%s", name);
        for (const auto& arg : reply.args) {
            printf(" %s", arg.c_str());
        }
        printf("\n");
    };
    switch (reply.type) {
        case MessageType::Success: line("SUCCESS"); return 0;
        case MessageType::Value: line("VALUE"); return 0;
        case MessageType::Pending: line("PENDING"); return 0;
        case MessageType::KeysReply:
            for (const auto& key : reply.args) {
                printf("%s\n", key.c_str());
            }
            return 0;
        case MessageType::NotFound: line("NOT_FOUND"); return EXIT_NOT_FOUND;
        case MessageType::Err: line("ERR"); return EXIT_ERR;
        default: printf("unknown reply type 0x%02x\n", static_cast<unsigned>(reply.type)); return EXIT_CLIENT_ERROR;
    }
}

int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: %s HOST PORT COMMAND [ARGS...]\n", argv[0]);
        return EXIT_CLIENT_ERROR;
    }
    try {
        Message request{};
        bool known = false;
        for (const CommandSpec& spec : command_specs) {
            if (strcmp(argv[3], spec.name) == 0) {
                request.type = spec.message;
                known = true;
            }
        }
        if (!known) {
            // let the server answer with its own error: send an unused command type
            request.type = static_cast<MessageType>(0x7f);
        }
        for (int i = 4; i < argc; ++i) {
            request.args.push_back(argv[i]);
        }

        Fd fd = connect_to(argv[1], argv[2]);
        send_all(fd, encode(request));
        FrameReader reader(fd);
        auto reply = reader.read_message();
        if (!reply) {
            fprintf(stderr, "server closed the connection without a reply\n");
            return EXIT_CLIENT_ERROR;
        }
        return show(*reply);
    }
    catch (const std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return EXIT_CLIENT_ERROR;
    }
}
