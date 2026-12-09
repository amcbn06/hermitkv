#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <stdexcept>

#include "common/check.h"
#include "common/fd.h"
#include "common/frame_reader.h"
#include "common/command.h"
#include "common/store.h"
#include "common/execute.h"

const uint16_t PORT = 2357;
const int MAX_PENDING = 64;

void send_all(const Fd& client, const std::string& message) {
    for (size_t sent = 0; sent < message.size(); ) {
        sent += (size_t)check(send(client.get(), message.c_str() + sent, message.size() - sent, MSG_NOSIGNAL), "send");
    }
}

// package the raw fd and a ptr to store to pass to client
struct ClientArgs {
    int fd;
    Store* store;
};

void* serve_client(void* arg) {
    // take everything out of the struct first, nothing here can throw
    auto* args = static_cast<ClientArgs*>(arg);
    Fd client(args->fd);
    Store* store = args->store;
    delete args;

    try {
        FrameReader reader(client);
        while (auto message = reader.read_message()) {
            Message reply{};
            try {
                reply = execute(*store, command_from(message.value()));
            }
            catch (const std::invalid_argument& e) {
                reply = Message{MessageType::Err, {e.what()}};
            }

            send_all(client, encode(reply));
        }
        printf("client %d disconnected!\n", client.get());
        fflush(stdout);
    }
    catch (const std::exception& e) {
        fprintf(stderr, "client %d error: %s\n", client.get(), e.what());
    }

    return nullptr;
}

int main() {
    try {
        Fd listener{check(socket(AF_INET, SOCK_STREAM, 0), "socket")};

        // let a restarted server bind while connections of the old one sit in TIME_WAIT
        int yes = 1;
        check(setsockopt(listener.get(), SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)), "setsockopt");

        sockaddr_in server_addr = {};
        server_addr.sin_family = AF_INET; // set IPv4
        server_addr.sin_addr.s_addr = htonl(INADDR_ANY); // accept any address
        server_addr.sin_port = htons(PORT); // set the port

        // bind socket to address
        check(bind(listener.get(), (sockaddr *)&server_addr, sizeof(server_addr)), "bind");

        // start listening for clients
        check(listen(listener.get(), MAX_PENDING), "listen");

        printf("started listening!\naddress: ");
        for (int i = 0; i < 4; ++i) {
            printf("%d%c", (uint32_t(server_addr.sin_addr.s_addr) >> (i << 3)) & 255, ".:"[i + 1 == 4]);
        }
        printf("%d\n", PORT);
        fflush(stdout);

        Store store;

        // start serving clients
        while (true) {
            try {
                sockaddr_in client_addr = {};
                socklen_t client_len = sizeof(client_addr);

                Fd client{check(accept(listener.get(), (sockaddr *)&client_addr, &client_len), "accept")};

                printf("client %d connected!\n", client.get());
                fflush(stdout);

                // package the raw fd of client without giving up ownership yet
                auto* args = new ClientArgs{client.get(), &store};

                pthread_t tid;
                int err = pthread_create(&tid, nullptr, serve_client, args);
                if (err != 0) {
                    // thread failed, so this loop is still the owner
                    delete args;
                    // "client" will gracefully close the socket when it goes out of scope
                    throw std::system_error(err, std::generic_category(), "pthread_create");
                }

                // the thread creation succeeded and now owns the fd and the args
                client.release();
                pthread_detach(tid);
            }
            catch (const std::exception &e) {
                fprintf(stderr, "accept loop: %s\n", e.what());
            }
        }
    }
    catch (const std::exception &e) {
        fprintf(stderr, "fatal: %s\n", e.what());
        return 1;
    }

    return 0;
}
