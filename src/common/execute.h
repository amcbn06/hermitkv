#pragma once
#include <string>

#include "common/command.h"
#include "common/store.h"

// Runs a command on the store and returns the reply
inline std::string execute(Store& store, const Command& command) {
    std::string response;
    switch (command.type) {
        // set the key, reply SUCCESS
        case CommandType::Set: {
            store.set(command.args[0], command.args[1]);
            response = "SUCCESS";
            break;
        }
        // reply VALUE <value>, or NOT_FOUND if the key is missing
        case CommandType::Get: {
            auto result = store.get(command.args[0]);
            response = result ? "VALUE " + result.value() : "NOT_FOUND";
            break;
        }
        // reply SUCCESS if the key existed, NOT_FOUND if not
        case CommandType::Del: {
            response = store.del(command.args[0]) ? "SUCCESS" : "NOT_FOUND";
            break;
        }
        // reply KEYS followed by " <key>" for each key
        case CommandType::Keys: {
            auto keys = store.keys();
            response = "KEYS";
            for (const auto& key : keys) {
                response += " " + key;
            }
            break;
        }
    }
    return response;
}
