# asciiforge design

asciiforge is a small C++17 engine for grid games drawn in a terminal. This note
explains how a frame gets from game state to the screen and why each layer exists.

## Layers

```
 demo/main.cpp            argument parsing, interactive vs. --replay
        │
 World (world.hpp)        game rules: input → moves → enemy steps → collisions
        │ draw()
 ScreenBuffer             grid of Cell {char, fg, bg}
        │ compute_diff(current, previous)
 BufferDiff               changed cells only (or every cell on a full redraw)
        │ render_diff_to_ansi()
 ITerminal::write()       PosixTerminal | Win32Terminal | NullTerminal
```

Everything above `ITerminal` is platform independent and has no clock or I/O, which
is what makes the headless replay and the unit tests deterministic.

## Game loop

`GameLoop` is a fixed-timestep loop (Glenn Fiedler's "Fix Your Timestep"): real
elapsed time is accumulated and consumed in `dt = 1/60 s` updates, and rendering
gets `alpha = accumulator / dt` for interpolation. Frame time is clamped to
`max_frame_time` (0.25 s) so a stall does not trigger a burst of catch-up updates
(the "spiral of death"). The clock is injected (`IClock`), so tests drive it with
`MockClock`.

## World and collisions

`World::tick(keys)` applies one fixed update:

1. Each key is applied in order; a successful move is followed by a collision check.
2. Every `enemy_step_ticks` updates (15 at 60 Hz, so 4 steps per second) each enemy
   patrols one cell and collisions are checked again.

Checking after every individual move is the fix for a tunnelling bug in the original
demo. It moved the player and the enemies first and compared positions once at the
end of the tick. When the player stepped into an enemy's cell on the same tick the
enemy stepped into the player's old cell, the two swapped places and no collision
was seen. `tests/test_world.cpp` reproduces that exact case.

## Rendering

`compute_diff` compares the new buffer with the one drawn last frame. Only changed
cells are emitted, each preceded by a cursor move unless it directly follows the
previous cell on the same row, and SGR colour codes are emitted only when the colour
changes. A full redraw (first frame, or after a size change) starts with `ESC[2J`:
cells outside a smaller new buffer are not in the diff, so without the clear the old
frame's text stayed on screen. Control bytes in cells are drawn as `?`; a `\n` or
`ESC` written as a cell would move the cursor or open an escape sequence and corrupt
the rest of the frame.

## Terminals

| Backend | Used on | Input | Notes |
| --- | --- | --- | --- |
| `PosixTerminal` | Linux, macOS | termios raw mode, `VMIN=0`, `VTIME=0` non-blocking `read()` | alternate screen, cursor hidden, state restored on exit and on SIGINT/SIGTERM/SIGHUP/SIGQUIT |
| `Win32Terminal` | Windows | `ReadConsoleInputW` key events | enables `ENABLE_VIRTUAL_TERMINAL_PROCESSING` for ANSI output |
| `NullTerminal` | tests | injected key queue | records output for assertions |

Before this backend existed, Linux and macOS used `NullTerminal` as the "platform"
terminal: the demo drew into an in-memory string that grew every frame, read no
input, and never exited.

`KeyDecoder` turns raw bytes into keys. Arrow keys arrive as `ESC [ A`, `ESC O A`
(application cursor mode) or `ESC [ 1 ; 5 A` (with modifiers), and a `read()` can end
in the middle of one, so incomplete sequences are kept for the next read. A lone
`ESC` is only reported once a read returns no further bytes.

Terminal restoration is in an `atexit` hook and a signal handler, and uses only
async-signal-safe calls (`write`, `tcsetattr`), so Ctrl+C never leaves the shell
without echo. `ISIG` stays enabled in raw mode so Ctrl+C still delivers SIGINT.

## Testing

- **Unit tests** (Catch2): buffer, diff renderer, map loader, collision, entities,
  game loop with a mock clock, key decoder, world rules.
- **Headless replay**: `asciiforge_demo --replay KEYS` runs the real game rules one
  tick per character and prints the last frame. CI checks a fixed script ends with
  `ticks=286 caught=1`.
- **Real terminal**: `tools/pty_smoke.py` runs the demo in a pseudo-terminal, sends
  arrow-key escape sequences and `q`, and checks that the player moved, the exit
  status is 0, and ECHO/ICANON are back on. It repeats the run with SIGINT.
- **Sanitizers**: the whole suite plus both demo runs under ASan and UBSan.
- **Demo GIF**: `docs/demo.gif` is rendered by `tools/render_gif.py` from the
  `--frames` output of a real replay, not drawn by hand.

## Not done yet

- No resize handling: the buffer size is fixed at start.
- One byte per cell, so no UTF-8 glyphs or wide characters.
- No interpolation in the demo: `alpha` is computed but entities move on whole cells.
