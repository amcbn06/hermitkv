#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "common/command.h"
#include "common/execute.h"
#include "common/protocol.h"
#include "common/store.h"
#include "common/test.h"

using Args = std::vector<std::string>;

// parses a line and runs it, so the tests cover parse() and execute() together
Message run(Store& store, const std::string& line) {
    return execute(store, parse(line));
}

// a reply with the given type and arguments
Message reply(MessageType type, Args args = {}) {
    return Message{type, args};
}

// the arguments of a reply, sorted
Args sorted_args(const Message& message) {
    Args args = message.args;
    std::sort(args.begin(), args.end());
    return args;
}

int main() {
    // 1. SET stores a value, GET reads it, a second SET replaces it, GET on a missing key replies NOT_FOUND
    {
        Store store;
        CHECK(run(store, "GET aaa") == reply(MessageType::NotFound));
        CHECK(run(store, "SET aaa bbb") == reply(MessageType::Success));
        CHECK(run(store, "GET aaa") == reply(MessageType::Value, {"bbb"}));
        CHECK(run(store, "SET aaa ccc") == reply(MessageType::Success));
        CHECK(run(store, "GET aaa") == reply(MessageType::Value, {"ccc"}));
    }

    // 2. DEL on an existing key replies SUCCESS, a second DEL replies NOT_FOUND
    {
        Store store;
        run(store, "SET aaa bbb");
        run(store, "SET ccc ddd");
        CHECK(run(store, "DEL aaa") == reply(MessageType::Success));
        CHECK(run(store, "GET aaa") == reply(MessageType::NotFound));
        CHECK(run(store, "GET ccc") == reply(MessageType::Value, {"ddd"})); // other keys are left alone
        CHECK(run(store, "DEL aaa") == reply(MessageType::NotFound));
    }

    // 3. KEYS replies with no arguments on an empty store, then one argument per key (order is unspecified, so compare sorted)
    {
        Store store;
        CHECK(run(store, "KEYS") == reply(MessageType::KeysReply));
        run(store, "SET bbb 1");
        CHECK(run(store, "KEYS") == reply(MessageType::KeysReply, {"bbb"}));
        run(store, "SET xyz 2");
        run(store, "SET aaa 3");
        Message keys = run(store, "KEYS");
        CHECK(keys.type == MessageType::KeysReply);
        CHECK(sorted_args(keys) == (Args{"aaa", "bbb", "xyz"}));
        run(store, "DEL bbb");
        CHECK(sorted_args(run(store, "KEYS")) == (Args{"aaa", "xyz"}));
    }

    // 4. keys and values with spaces and newlines are kept as they are (a text line could not carry them)
    {
        Store store;
        Command set{CommandType::Set, {"a key", "hello world\nbye"}};
        CHECK(execute(store, set) == reply(MessageType::Success));
        Command get{CommandType::Get, {"a key"}};
        CHECK(execute(store, get) == reply(MessageType::Value, {"hello world\nbye"}));
    }

    // 5. a recognised command that is not built yet is confirmed with its name and arguments, and changes nothing
    {
        Store store;
        CHECK(run(store, "SUBSCRIBE a") == reply(MessageType::Pending, {"SUBSCRIBE", "a"}));
        CHECK(run(store, "ADD n 5") == reply(MessageType::Pending, {"ADD", "n", "5"}));
        CHECK(run(store, "MULTI") == reply(MessageType::Pending, {"MULTI"}));
        CHECK(run(store, "KEYS") == reply(MessageType::KeysReply));
    }

    if (exit_code_() == 0) {
        fprintf(stdout, "%s: all ok\n", __FILE__);
    }
    return exit_code_();
}
