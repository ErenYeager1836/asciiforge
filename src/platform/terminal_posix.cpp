#ifndef _WIN32

#include "terminal_posix.hpp"

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <sys/ioctl.h>
#include <unistd.h>

namespace asciiforge {

namespace {

// Saved state lives in statics so the signal handler and atexit hook can restore it.
termios g_original{};
volatile std::sig_atomic_t g_raw_active = 0;
constexpr char kEnter[] = "\033[?1049h\033[?25l\033[2J\033[H";
constexpr char kLeave[] = "\033[0m\033[?25h\033[?1049l";

void write_all(const char* data, size_t len) noexcept {
    while (len > 0) {
        const ssize_t n = ::write(STDOUT_FILENO, data, len);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return;
        }
        data += n;
        len -= static_cast<size_t>(n);
    }
}

void restore_terminal() noexcept {
    if (g_raw_active) {
        g_raw_active = 0;
        write_all(kLeave, sizeof(kLeave) - 1);  // write() and tcsetattr() are async-signal-safe
        ::tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_original);
    }
}

void on_fatal_signal(int sig) {
    restore_terminal();
    std::signal(sig, SIG_DFL);
    std::raise(sig);
}

} // namespace

PosixTerminal::~PosixTerminal() {
    shutdown();
}

bool PosixTerminal::init() {
    if (initialized_) {
        return true;
    }
    if (!::isatty(STDIN_FILENO) || !::isatty(STDOUT_FILENO)) {
        return false;
    }
    if (::tcgetattr(STDIN_FILENO, &g_original) != 0) {
        return false;
    }
    termios raw = g_original;
    raw.c_iflag &= ~static_cast<tcflag_t>(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~static_cast<tcflag_t>(OPOST);
    raw.c_cflag |= CS8;
    raw.c_lflag &= ~static_cast<tcflag_t>(ECHO | ICANON | IEXTEN);  // keep ISIG: Ctrl+C still works
    raw.c_cc[VMIN] = 0;   // read() returns immediately...
    raw.c_cc[VTIME] = 0;  // ...with whatever bytes are available
    if (::tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
        return false;
    }
    g_raw_active = 1;

    static bool hooks_installed = false;
    if (!hooks_installed) {
        hooks_installed = true;
        std::atexit(restore_terminal);
        for (int sig : {SIGINT, SIGTERM, SIGHUP, SIGQUIT}) {
            std::signal(sig, on_fatal_signal);
        }
    }

    write_all(kEnter, sizeof(kEnter) - 1);
    initialized_ = true;
    return true;
}

void PosixTerminal::shutdown() {
    if (!initialized_) {
        return;
    }
    restore_terminal();
    initialized_ = false;
}

TerminalSize PosixTerminal::get_size() const {
    winsize ws{};
    if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        return TerminalSize{ws.ws_col, ws.ws_row};
    }
    return TerminalSize{80, 25};
}

void PosixTerminal::write(std::string_view text) {
    write_all(text.data(), text.size());
}

Key PosixTerminal::poll_key() {
    if (!initialized_) {
        return Key::None;
    }
    if (ready_.empty()) {
        char buf[64];
        ssize_t n = 0;
        do {
            n = ::read(STDIN_FILENO, buf, sizeof buf);
        } while (n < 0 && errno == EINTR);
        if (n > 0) {
            decoder_.feed(std::string_view(buf, static_cast<size_t>(n)));
        }
        for (Key k : decoder_.drain(/*input_idle=*/n <= 0)) {
            ready_.push_back(k);
        }
    }
    if (ready_.empty()) {
        return Key::None;
    }
    const Key k = ready_.front();
    ready_.pop_front();
    return k;
}

std::unique_ptr<ITerminal> create_platform_terminal() {
    return std::make_unique<PosixTerminal>();
}

} // namespace asciiforge

#endif // _WIN32
