#include <sys/socket.h>
#include <netinet/in.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include <stdexcept>

#include "common/check.h"
#include "common/fd.h"
#include "common/line_reader.h"
#include "common/command.h"

const uint16_t PORT = 2357;

void send_all(const Fd& client, const std::string& message) {
    for (size_t sent = 0; sent < message.size(); ) {
        sent += (size_t)check(send(client.get(), message.c_str() + sent, message.size() - sent, MSG_NOSIGNAL), "send");
    }
}

int main() {
    try {
        Fd listener{check(socket(AF_INET, SOCK_STREAM, 0), "socket")};

        sockaddr_in server_addr = {};
        server_addr.sin_family = AF_INET; // set IPv4
        server_addr.sin_addr.s_addr = htonl(INADDR_ANY); // accept any address
        server_addr.sin_port = htons(PORT); // set the port

        // bind socket to address
        check(bind(listener.get(), (sockaddr *)&server_addr, sizeof(server_addr)), "bind");

        // start listening for clients
        check(listen(listener.get(), 1), "listen");

        printf("started listening!\naddress: ");
        for (int i = 0; i < 4; ++i) {
            printf("%d%c", (uint32_t(server_addr.sin_addr.s_addr) >> (i << 3)) & 255, ".:"[i + 1 == 4]);
        }
        printf("%d\n", PORT);

        // start serving clients
        while (true) {
            try {
                sockaddr_in client_addr = {};
                socklen_t client_len = sizeof(client_addr);

                Fd client{check(accept(listener.get(), (sockaddr *)&client_addr, &client_len), "accept")};

                printf("connected to client!\n");

                // echo the messages sent by the client, line by line
                LineReader reader(client);
                while (auto line = reader.read_line()) {
                    std::string response;
                    try {
                        Command command = parse(line.value());
                        static const std::unordered_map<CommandType, std::string> enum_to_name = {
                            { CommandType::Set, "SET" },
                            { CommandType::Get, "GET" },
                            { CommandType::Del, "DEL" },
                            { CommandType::Keys, "KEYS" },
                        };
                        response = enum_to_name.find(command.type)->second;
                        for (const auto& arg : command.args) {
                            response += " " + arg;
                        }
                        response += "\n";
                    }
                    catch(const std::invalid_argument& e) {
                        response = "ERR " + std::string(e.what()) + "\n";
                    }
                    
                    send_all(client, response);
                }

                printf("client disconnected!\n");
            }
            catch (const std::system_error &e) {
                fprintf(stderr, "error: %s\n", e.what());
            }
        }
    }
    catch (const std::system_error &e) {
        fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }

    return 0;
}
