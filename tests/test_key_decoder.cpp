#include <catch2/catch_test_macros.hpp>

#include "platform/key_decoder.hpp"

#include <vector>

using namespace asciiforge;

TEST_CASE("KeyDecoder: plain keys are case-insensitive", "[keys]") {
    KeyDecoder d;
    d.feed("wAsDq \r");
    CHECK(d.drain(true) == std::vector<Key>{Key::W, Key::A, Key::S, Key::D, Key::Q, Key::Space, Key::Enter});
}

TEST_CASE("KeyDecoder: CSI, SS3 and modified arrows", "[keys]") {
    KeyDecoder d;
    d.feed("\x1b[A\x1bOB\x1b[1;5C\x1b[D");
    CHECK(d.drain(false) == std::vector<Key>{Key::Up, Key::Down, Key::Right, Key::Left});
}

TEST_CASE("KeyDecoder: a sequence split across reads is reassembled", "[keys]") {
    KeyDecoder d;
    d.feed("w\x1b[");
    CHECK(d.drain(false) == std::vector<Key>{Key::W});
    CHECK(d.has_pending_bytes());
    d.feed("C");
    CHECK(d.drain(false) == std::vector<Key>{Key::Right});
    CHECK_FALSE(d.has_pending_bytes());
}

TEST_CASE("KeyDecoder: lone ESC waits for more input, then counts as Escape", "[keys]") {
    KeyDecoder d;
    d.feed("\x1b");
    CHECK(d.drain(false).empty());
    CHECK(d.drain(true) == std::vector<Key>{Key::Escape});
}

TEST_CASE("KeyDecoder: unknown CSI sequences become Other, not stray letters", "[keys]") {
    KeyDecoder d;
    d.feed("\x1b[15~d");  // F5 then 'd'
    CHECK(d.drain(true) == std::vector<Key>{Key::Other, Key::D});
}
