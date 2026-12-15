#pragma once

#ifndef _WIN32

#include "key_decoder.hpp"
#include "terminal.hpp"

#include <deque>
#include <termios.h>

namespace asciiforge {

// Linux/macOS terminal: raw non-blocking input through termios, output through
// ANSI escapes on the alternate screen. The original terminal state is restored on
// shutdown(), on normal exit and on SIGINT/SIGTERM/SIGHUP, so a crash or Ctrl+C
// never leaves the user's shell without echo.
class PosixTerminal : public ITerminal {
public:
    PosixTerminal() = default;
    ~PosixTerminal() override;

    bool init() override;
    void shutdown() override;
    bool is_initialized() const noexcept override { return initialized_; }

    TerminalSize get_size() const override;
    void write(std::string_view text) override;
    void flush() override {}
    Key poll_key() override;

private:
    bool initialized_{false};
    KeyDecoder decoder_;
    std::deque<Key> ready_;
};

} // namespace asciiforge

#endif
