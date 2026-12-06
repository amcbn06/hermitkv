#pragma once
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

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

// Parses line into a known command (SET, GET, DEL, KEYS)
// Throws on empty command, unknown command, wrong number of arguments
inline Command parse(const std::string& line) {
    struct Spec {
        CommandType type;
        size_t arg_count;
    };
    static const std::unordered_map<std::string, Spec> specs = {
        { "SET", { CommandType::Set, 2 } },
        { "GET", { CommandType::Get, 1 } },
        { "DEL", { CommandType::Del, 1 } },
        { "KEYS", { CommandType::Keys, 0 } },
    };
    // using istringstream we can automatically split based on spaces, tabs and \r
    std::istringstream words(line);
    std::string name;
    if (!(words >> name)) {
        throw std::invalid_argument("empty command");
    }
    auto it = specs.find(name);
    if (it == specs.end()) {
        throw std::invalid_argument("unknown command");
    }
    Spec spec = it->second;
    // Parse the arguments
    std::vector<std::string> args;
    for (std::string arg; words >> arg; ) {
        args.push_back(arg);
    }
    if (args.size() != spec.arg_count) {
        throw std::invalid_argument("wrong number of arguments");
    }
    return Command{spec.type, args};
}
