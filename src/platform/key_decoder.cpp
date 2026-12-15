#include "key_decoder.hpp"

namespace asciiforge {

Key key_from_byte(unsigned char byte) noexcept {
    switch (byte) {
        case 'w': case 'W': return Key::W;
        case 'a': case 'A': return Key::A;
        case 's': case 'S': return Key::S;
        case 'd': case 'D': return Key::D;
        case 'q': case 'Q': return Key::Q;
        case '\r': case '\n': return Key::Enter;
        case ' ': return Key::Space;
        case 0x1b: return Key::Escape;
        default: return Key::Other;
    }
}

Key key_from_char(char c) noexcept {
    return key_from_byte(static_cast<unsigned char>(c));
}

namespace {
Key arrow(char final_byte) noexcept {
    switch (final_byte) {
        case 'A': return Key::Up;
        case 'B': return Key::Down;
        case 'C': return Key::Right;
        case 'D': return Key::Left;
        default: return Key::Other;
    }
}
} // namespace

void KeyDecoder::feed(std::string_view bytes) {
    pending_.append(bytes.data(), bytes.size());
}

std::vector<Key> KeyDecoder::drain(bool input_idle) {
    std::vector<Key> keys;
    size_t i = 0;
    const size_t n = pending_.size();
    while (i < n) {
        const char c = pending_[i];
        if (c != '\x1b') {
            keys.push_back(key_from_byte(static_cast<unsigned char>(c)));
            ++i;
            continue;
        }
        if (i + 1 >= n) {
            if (!input_idle) {
                break;  // maybe the start of a sequence: wait for more bytes
            }
            keys.push_back(Key::Escape);
            ++i;
            continue;
        }
        const char intro = pending_[i + 1];
        if (intro == 'O') {  // SS3: ESC O A
            if (i + 2 >= n) {
                if (!input_idle) break;
                keys.push_back(Key::Escape);
                i += 1;
                continue;
            }
            keys.push_back(arrow(pending_[i + 2]));
            i += 3;
            continue;
        }
        if (intro != '[') {  // ESC followed by an ordinary key (Alt+key or a real Esc)
            keys.push_back(Key::Escape);
            ++i;
            continue;
        }
        // CSI: ESC [ params... final, where final is in 0x40..0x7E
        size_t j = i + 2;
        while (j < n && !(pending_[j] >= 0x40 && pending_[j] <= 0x7E)) {
            ++j;
        }
        if (j >= n) {
            if (!input_idle) break;
            keys.push_back(Key::Escape);  // truncated garbage: report Escape, skip ESC
            i += 1;
            continue;
        }
        keys.push_back(arrow(pending_[j]));
        i = j + 1;
    }
    pending_.erase(0, i);
    return keys;
}

} // namespace asciiforge
