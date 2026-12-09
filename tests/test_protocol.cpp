#include <cstdio>
#include <stdexcept>
#include <string>

#include "common/protocol.h"
#include "common/test.h"

using Status = DecodeResult::Status;

// encode then decode, and check that the message and the consumed size come back unchanged
static void check_round_trip(const Message& message) {
    std::string frame = encode(message);
    DecodeResult result = decode(frame);
    CHECK(result.status == Status::Complete);
    CHECK(result.message.type == message.type);
    CHECK(result.message.args == message.args);
    CHECK(result.consumed == frame.size());
}

static std::string bytes(std::initializer_list<unsigned char> list) {
    return std::string(list.begin(), list.end());
}

int main() {
    // 1. round trips: normal, no arguments, empty argument, binary bytes, a long argument, several arguments
    {
        check_round_trip({ MessageType::Set, { "a", "bc" } });
        check_round_trip({ MessageType::Keys, {} });
        check_round_trip({ MessageType::Get, { "" } });
        check_round_trip({ MessageType::Value, { std::string("a\0b\xff\n", 5) } });
        // a length byte of 0xC8 (above 0x7f) once broke decode through sign extension
        check_round_trip({ MessageType::Value, { std::string(200, 'x') } });
        check_round_trip({ MessageType::KeysReply, { "k1", "k2", "k3", "k4" } });
    }

    // 2. exact bytes pin down the layout and the byte order
    {
        std::string expected = bytes({ 0, 0, 0, 12, 0x01, 0, 0, 0, 1, 'a', 0, 0, 0, 2, 'b', 'c' });
        CHECK(encode({ MessageType::Set, { "a", "bc" } }) == expected);
    }

    // 3. every proper prefix of a valid frame is incomplete
    {
        std::string frame = encode({ MessageType::Set, { "key", "value" } });
        for (size_t n = 0; n < frame.size(); ++n) {
            CHECK(decode(frame.substr(0, n)).status == Status::Incomplete);
        }
        CHECK(decode(frame).status == Status::Complete);
    }

    // 4. a bad length is reported at once, even when only the 4 length bytes have arrived
    {
        CHECK(decode(bytes({ 0, 0, 0, 0 })).status == Status::Corrupted);
        CHECK(decode(bytes({ 0, 0x10, 0, 1 })).status == Status::Corrupted); // MAX_FRAME + 1
        CHECK(decode(bytes({ 0xff, 0xff, 0xff, 0xff })).status == Status::Corrupted);
    }

    // 5. a corrupt body: an argument running past the frame, and stray bytes after the last argument
    {
        // body of 6: the type, then an argument that claims 9 bytes but only 1 is left
        CHECK(decode(bytes({ 0, 0, 0, 6, 0x01, 0, 0, 0, 9, 'a' })).status == Status::Corrupted);
        // body of 3: the type and 2 bytes, too few for an argument length
        CHECK(decode(bytes({ 0, 0, 0, 3, 0x04, 'x', 'y' })).status == Status::Corrupted);
    }

    // 6. two frames in one buffer: consumed tells where the second one starts
    {
        std::string first = encode({ MessageType::Get, { "a" } });
        std::string second = encode({ MessageType::Del, { "b" } });
        std::string both = first + second;
        DecodeResult one = decode(both);
        CHECK(one.status == Status::Complete);
        CHECK(one.consumed == first.size());
        CHECK(one.message.type == MessageType::Get);
        DecodeResult two = decode(both.substr(one.consumed));
        CHECK(two.status == Status::Complete);
        CHECK(two.consumed == second.size());
        CHECK(two.message.type == MessageType::Del);
        CHECK(two.message.args == std::vector<std::string>{ "b" });
    }

    // 7. encode refuses a frame above MAX_FRAME, and accepts one exactly at it
    {
        // body = 1 (type) + 4 (argument length) + the argument
        Message at_limit{ MessageType::Value, { std::string(MAX_FRAME - 5, 'x') } };
        CHECK(decode(encode(at_limit)).status == Status::Complete);
        Message over{ MessageType::Value, { std::string(MAX_FRAME - 4, 'x') } };
        bool threw = false;
        try {
            encode(over);
        }
        catch (const std::length_error&) {
            threw = true;
        }
        CHECK(threw);
    }

    if (exit_code_() == 0) {
        fprintf(stdout, "%s: all ok\n", __FILE__);
    }
    return exit_code_();
}
