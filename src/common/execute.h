#pragma once
#include <string>

#include "common/command.h"
#include "common/protocol.h"
#include "common/store.h"

// Runs a command on the store and returns the reply
inline Message execute(Store& store, const Command& command) {
    Message response{};
    switch (command.type) {
        // set the key, reply SUCCESS
        case CommandType::Set: {
            store.set(command.args[0], command.args[1]);
            response = { MessageType::Success, {} };
            break;
        }
        // reply VALUE <value>, or NOT_FOUND if the key is missing
        case CommandType::Get: {
            auto result = store.get(command.args[0]);
            response = result ? Message{ MessageType::Value, { result.value() } } : Message{ MessageType::NotFound, {} };
            break;
        }
        // reply SUCCESS if the key existed, NOT_FOUND if not
        case CommandType::Del: {
            response = { store.del(command.args[0]) ? MessageType::Success : MessageType::NotFound, {} };
            break;
        }
        // reply KEYS with one argument per key
        case CommandType::Keys: {
            response = { MessageType::KeysReply, store.keys() };
            break;
        }
    }
    return response;
}
