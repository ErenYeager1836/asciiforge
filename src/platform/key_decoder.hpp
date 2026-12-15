#pragma once

#include "terminal.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace asciiforge {

// Turns raw terminal input bytes into Keys.
//
// Terminals send arrow keys as escape sequences (ESC [ A, or ESC O A in
// application-cursor mode, or ESC [ 1 ; 5 A with modifiers). A read() can end in
// the middle of a sequence, so incomplete input is kept until the next feed().
// A lone ESC is ambiguous until we know no more bytes are coming: pass
// `input_idle = true` when the last read returned nothing to flush it as Escape.
class KeyDecoder {
public:
    void feed(std::string_view bytes);
    std::vector<Key> drain(bool input_idle);
    bool has_pending_bytes() const noexcept { return !pending_.empty(); }

private:
    std::string pending_;
};

// Maps a single printable byte to a Key (case-insensitive WASD/Q, Enter, Space).
Key key_from_byte(unsigned char byte) noexcept;

} // namespace asciiforge
