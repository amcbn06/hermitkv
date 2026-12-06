#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "common/store.h"
#include "common/test.h"

// keys() has no defined order, so sort before comparing
std::vector<std::string> sorted_keys(const Store& store) {
    std::vector<std::string> keys = store.keys();
    std::sort(keys.begin(), keys.end());
    return keys;
}

int main() {
    // 1. missing key: get returns nothing and does not create the key
    {
        Store store;
        CHECK(store.get("aaa") == std::nullopt);
        CHECK(store.keys().empty());
    }

    // 2. set stores a value, a second set on the same key replaces it
    {
        Store store;
        store.set("aaa", "bbb");
        CHECK(store.get("aaa") == "bbb");
        store.set("aaa", "ccc");
        CHECK(store.get("aaa") == "ccc");
    }

    // 3. del removes an existing key and leaves the others alone, del on a missing key returns false
    {
        Store store;
        store.set("aaa", "bbb");
        store.set("ccc", "ddd");
        CHECK(store.del("aaa") == true); // deleted
        CHECK(store.get("aaa") == std::nullopt); // deletion worked
        CHECK(store.get("ccc") == "ddd"); // deletion didn't interfere with other keys
        CHECK(store.del("aaa") == false); // already deleted
        CHECK(store.del("zzz") == false); // never existed
    }

    // 4. keys is empty on a new store, then lists every key
    {
        Store store;
        CHECK(store.keys().empty());
        store.set("bbb", "1");
        store.set("xyz", "2");
        store.set("aaa", "3");
        CHECK(sorted_keys(store) == (std::vector<std::string>{ "aaa", "bbb", "xyz" }));
    }

    // 5. empty string as a value is not a missing key
    {
        Store store;
        store.set("aaa", "");
        CHECK(store.get("aaa") != std::nullopt);
        CHECK(store.get("aaa") == "");
        CHECK(sorted_keys(store) == std::vector<std::string>{ "aaa" });
        CHECK(store.del("aaa") == true);
    }

    if (exit_code_() == 0) {
        fprintf(stdout, "%s: all ok\n", __FILE__);
    }
    return exit_code_();
}
