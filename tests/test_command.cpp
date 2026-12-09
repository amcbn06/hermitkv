#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/command.h"
#include "common/test.h"

using Args = std::vector<std::string>;

// returns the error message parse() throws for this line, or "" if it does not throw
std::string error_of(const std::string& line) {
    try {
        parse(line);
    } catch (const std::invalid_argument& e) {
        return e.what();
    }
    return "";
}

// same for command_from()
std::string frame_error_of(const Message& message) {
    try {
        command_from(message);
    } catch (const std::invalid_argument& e) {
        return e.what();
    }
    return "";
}

int main() {
    // 1. every command
    {
        Command set = parse("SET a 1");
        CHECK(set.type == CommandType::Set && set.args == (Args{"a", "1"}));
        Command get = parse("GET a");
        CHECK(get.type == CommandType::Get && get.args == (Args{"a"}));
        Command del = parse("DEL a");
        CHECK(del.type == CommandType::Del && del.args == (Args{"a"}));
        Command keys = parse("KEYS");
        CHECK(keys.type == CommandType::Keys && keys.args.empty());
    }

    // 2. extra whitespace, tabs and \r
    {
        Command command = parse("  GET \t key  \r");
        CHECK(command.type == CommandType::Get && command.args == (Args{"key"}));
    }

    // 3. empty or blank line
    CHECK(error_of("") == "empty command");
    CHECK(error_of("     ") == "empty command");
    CHECK(error_of(" \r \t \r") == "empty command");

    // 4. reject unknown commands (command names are case-sensitive)
    CHECK(error_of("set a 1") == "unknown command");
    CHECK(error_of("FLY away") == "unknown command");

    // 5. wrong number of arguments
    CHECK(error_of("SET a") == "wrong number of arguments");
    CHECK(error_of("SET a 1 2") == "wrong number of arguments");
    CHECK(error_of("GET") == "wrong number of arguments");
    CHECK(error_of("GET a b") == "wrong number of arguments");
    CHECK(error_of("DEL") == "wrong number of arguments");
    CHECK(error_of("KEYS a") == "wrong number of arguments");

    // 6. command_from: every command type, with the arguments passed through untouched (spaces and newlines included)
    {
        Command set = command_from({ MessageType::Set, { "message", "hello\nworld" } });
        CHECK(set.type == CommandType::Set && set.args == (Args{"message", "hello\nworld"}));
        Command get = command_from({ MessageType::Get, { "a" } });
        CHECK(get.type == CommandType::Get && get.args == (Args{"a"}));
        Command del = command_from({ MessageType::Del, { "a" } });
        CHECK(del.type == CommandType::Del && del.args == (Args{"a"}));
        Command keys = command_from({ MessageType::Keys, {} });
        CHECK(keys.type == CommandType::Keys && keys.args.empty());
    }

    // 7. command_from rejects unknown types, reply types and the wrong number of arguments
    {
        CHECK(frame_error_of({ static_cast<MessageType>(0x7f), {} }) == "unknown command");
        CHECK(frame_error_of({ MessageType::Success, {} }) == "unknown command");
        CHECK(frame_error_of({ MessageType::Value, { "x" } }) == "unknown command");
        CHECK(frame_error_of({ MessageType::Set, { "a" } }) == "wrong number of arguments");
        CHECK(frame_error_of({ MessageType::Set, { "a", "1", "2" } }) == "wrong number of arguments");
        CHECK(frame_error_of({ MessageType::Get, {} }) == "wrong number of arguments");
        CHECK(frame_error_of({ MessageType::Keys, { "a" } }) == "wrong number of arguments");
    }

    if (exit_code_() == 0) {
        fprintf(stdout, "%s: all ok\n", __FILE__);
    }
    return exit_code_();
}
