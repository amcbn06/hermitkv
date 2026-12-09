#pragma once
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/protocol.h"

enum class CommandType {
    Set,
    Get,
    Del,
    Keys,
};

struct Command {
    CommandType type;
    std::vector<std::string> args;
};

// One row per command: its text name (for parse), its frame type (for command_from) and its argument count
struct CommandSpec {
    const char* name;
    MessageType message;
    CommandType command;
    size_t arg_count;
};

inline const CommandSpec command_specs[] = {
    { "SET", MessageType::Set, CommandType::Set, 2 },
    { "GET", MessageType::Get, CommandType::Get, 1 },
    { "DEL", MessageType::Del, CommandType::Del, 1 },
    { "KEYS", MessageType::Keys, CommandType::Keys, 0 },
};

// Builds the command, or throws if the number of arguments is wrong
inline Command make_command(const CommandSpec& spec, std::vector<std::string> args) {
    if (args.size() != spec.arg_count) {
        throw std::invalid_argument("wrong number of arguments");
    }
    return Command{spec.command, args};
}

// Parses line into a known command (SET, GET, DEL, KEYS)
// Throws on empty command, unknown command, wrong number of arguments
inline Command parse(const std::string& line) {
    // using istringstream we can automatically split based on spaces, tabs and \r
    std::istringstream words(line);
    // parse the name
    std::string name;
    if (!(words >> name)) {
        throw std::invalid_argument("empty command");
    }
    for (const CommandSpec& spec : command_specs) {
        if (name != spec.name) {
            continue;
        }
        // parse the args
        std::vector<std::string> args;
        for (std::string arg; words >> arg; ) {
            args.push_back(arg);
        }
        return make_command(spec, args);
    }
    throw std::invalid_argument("unknown command");
}

// Turns a decoded frame into a known command
// Throws on a type that is not a client command (unknown, or a reply type), and on the wrong number of arguments
inline Command command_from(const Message& message) {
    for (const CommandSpec& spec : command_specs) {
        if (message.type == spec.message) {
            return make_command(spec, message.args);
        }
    }
    throw std::invalid_argument("unknown command");
}
