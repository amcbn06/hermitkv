#pragma once
#include <cctype>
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
    Ttl,
    Subscribe,
    Unsubscribe,
    Multi,
    Exec,
    Discard,
    Add,
    Update,
    Save,
    Info,
    Digest,
    Promote,
};

struct Command {
    CommandType type;
    std::vector<std::string> args;
};

// One row per command: its text name (for parse), its frame type (for command_from), its argument count range
// and the index of the argument that must be an integer (-1 if none)
struct CommandSpec {
    const char* name;
    MessageType message;
    CommandType command;
    size_t min_args;
    size_t max_args;
    int integer_arg;
};

// Row format: { text name, frame type, command type, min args, max args, index of the integer argument or -1 }
// e.g. { "SET", MessageType::Set, CommandType::Set, 2, 3, 2 } is SET key value [ttl_ms], where argument 2 must be an integer
inline const CommandSpec command_specs[] = {
    { "SET", MessageType::Set, CommandType::Set, 2, 3, 2 },
    { "GET", MessageType::Get, CommandType::Get, 1, 1, -1 },
    { "DEL", MessageType::Del, CommandType::Del, 1, 1, -1 },
    { "KEYS", MessageType::Keys, CommandType::Keys, 0, 0, -1 },
    { "TTL", MessageType::Ttl, CommandType::Ttl, 1, 1, -1 },
    { "SUBSCRIBE", MessageType::Subscribe, CommandType::Subscribe, 1, 1, -1 },
    { "UNSUBSCRIBE", MessageType::Unsubscribe, CommandType::Unsubscribe, 1, 1, -1 },
    { "MULTI", MessageType::Multi, CommandType::Multi, 0, 0, -1 },
    { "EXEC", MessageType::Exec, CommandType::Exec, 0, 0, -1 },
    { "DISCARD", MessageType::Discard, CommandType::Discard, 0, 0, -1 },
    { "ADD", MessageType::Add, CommandType::Add, 2, 3, 2 },
    { "UPDATE", MessageType::Update, CommandType::Update, 2, 2, -1 },
    { "SAVE", MessageType::Save, CommandType::Save, 0, 0, -1 },
    { "INFO", MessageType::Info, CommandType::Info, 0, 0, -1 },
    { "DIGEST", MessageType::Digest, CommandType::Digest, 0, 0, -1 },
    { "PROMOTE", MessageType::Promote, CommandType::Promote, 0, 0, -1 },
};

// The text name of a command type, for replies
inline const char* name_of(CommandType type) {
    for (const CommandSpec& spec : command_specs) {
        if (spec.command == type) {
            return spec.name;
        }
    }
    return "?";
}

// An optional minus sign, then 1 to 18 digits
inline bool is_integer(const std::string& text) {
    size_t i = (!text.empty() && text[0] == '-') ? 1 : 0;
    if (i == text.size() || text.size() - i > 18) {
        return false;
    }
    for (; i < text.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }
    return true;
}

// Builds the command, or throws if the number of arguments is wrong or a numeric argument is not an integer
inline Command make_command(const CommandSpec& spec, std::vector<std::string> args) {
    if (args.size() < spec.min_args || args.size() > spec.max_args) {
        throw std::invalid_argument("wrong number of arguments");
    }
    if (spec.integer_arg >= 0 && args.size() > static_cast<size_t>(spec.integer_arg)
        && !is_integer(args[spec.integer_arg])) {
        throw std::invalid_argument("invalid number");
    }
    return Command{spec.command, args};
}

// Parses line into a known command (any row of command_specs)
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
