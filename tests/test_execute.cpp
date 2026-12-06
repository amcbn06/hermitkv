#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

#include "common/command.h"
#include "common/execute.h"
#include "common/store.h"
#include "common/test.h"

// parses a line and runs it, so the tests cover parse() and execute() together
std::string run(Store& store, const std::string& line) {
    return execute(store, parse(line));
}

// splits a reply into its space-separated words and sorts them
std::vector<std::string> sorted_words(const std::string& reply) {
    std::istringstream stream(reply);
    std::vector<std::string> words;
    for (std::string word; stream >> word;) {
        words.push_back(word);
    }
    std::sort(words.begin(), words.end());
    return words;
}

int main() {
    // 1. SET stores a value, GET reads it, a second SET replaces it, GET on a missing key replies NOT_FOUND
    {
        Store store;
        CHECK(run(store, "GET aaa") == "NOT_FOUND");
        CHECK(run(store, "SET aaa bbb") == "SUCCESS");
        CHECK(run(store, "GET aaa") == "VALUE bbb");
        CHECK(run(store, "SET aaa ccc") == "SUCCESS");
        CHECK(run(store, "GET aaa") == "VALUE ccc");
    }

    // 2. DEL on an existing key replies SUCCESS, a second DEL replies NOT_FOUND
    {
        Store store;
        run(store, "SET aaa bbb");
        run(store, "SET ccc ddd");
        CHECK(run(store, "DEL aaa") == "SUCCESS");
        CHECK(run(store, "GET aaa") == "NOT_FOUND");
        CHECK(run(store, "GET ccc") == "VALUE ddd"); // other keys are left alone
        CHECK(run(store, "DEL aaa") == "NOT_FOUND");
    }

    // 3. KEYS replies just KEYS on an empty store, then lists every key (order is unspecified, so compare sorted words)
    {
        Store store;
        CHECK(run(store, "KEYS") == "KEYS");
        run(store, "SET bbb 1");
        CHECK(run(store, "KEYS") == "KEYS bbb");
        run(store, "SET xyz 2");
        run(store, "SET aaa 3");
        CHECK(sorted_words(run(store, "KEYS")) == (std::vector<std::string>{ "KEYS", "aaa", "bbb", "xyz" }));
        run(store, "DEL bbb");
        CHECK(sorted_words(run(store, "KEYS")) == (std::vector<std::string>{ "KEYS", "aaa", "xyz" }));
    }

    if (exit_code_() == 0) {
        fprintf(stdout, "%s: all ok\n", __FILE__);
    }
    return exit_code_();
}
