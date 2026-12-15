# asciiforge

[![CI](https://github.com/ErenYeager1836/asciiforge/actions/workflows/ci.yml/badge.svg)](https://github.com/ErenYeager1836/asciiforge/actions/workflows/ci.yml)

asciiforge is a small C++17 engine for grid games drawn in a terminal: a double-buffered diff renderer that only redraws changed cells, a fixed-timestep game loop, a text tile-map loader, grid collision, patrolling enemies, and terminal backends for Linux, macOS and Windows. No runtime dependencies.

![asciiforge demo: the player walks into a patrolling enemy and is sent back to the start](docs/demo.gif)

The GIF is a real run: `asciiforge_demo --replay` plays [`tools/demo_script.txt`](tools/demo_script.txt) through the engine and [`tools/render_gif.py`](tools/render_gif.py) draws its frames.

## Status

**v0.2**
- Core platform-independent library: buffer, diff rendering, game loop, tile map, entities, collision, and `World` (the game rules, driven one tick at a time).
- Terminal backends: POSIX (termios raw mode, alternate screen, restores the terminal on exit and Ctrl+C), Win32 console, and a null backend for tests.
- Headless `--replay` mode, so the same game rules run in CI and produce the demo GIF.
- Tested on Linux (GCC, Clang), macOS and Windows (MSVC), plus an ASan/UBSan job and a real pseudo-terminal test.

How it fits together, and the bugs that shaped it, are in [docs/DESIGN.md](docs/DESIGN.md).

## Project Layout

```text
asciiforge/
  include/asciiforge/   Public headers (buffer, clock, collision, entity, game_loop, map, terminal)
  src/                  Core engine implementation:
                          buffer.cpp, game_loop.cpp, map.cpp, entity.cpp, collision.cpp
  src/world.cpp         Game rules (moves, enemy patrols, collisions, HUD)
  src/platform/         Terminal backends: terminal.hpp (interface), terminal_posix.cpp,
                          terminal_win32.cpp, terminal_null.cpp, key_decoder.cpp
  demo/                 Playable demonstration (main.cpp and maps/room1.txt)
  tests/                Catch2 unit tests covering all engine modules
  tools/                pty smoke test, demo script and GIF renderer
  docs/                 DESIGN.md and demo.gif
  CMakeLists.txt        Build configuration (C++17, CMake >= 3.20)
  README.md             Project documentation
  CONTRIBUTING.md       Contribution standards
  LICENSE               MIT License
  .gitignore            Ignored build and IDE artifacts
  .github/workflows/    CI: Windows MSVC, Ubuntu GCC and Clang, macOS, sanitizers
```

## Building

### Requirements
- C++17 compliant compiler (MSVC 2019+ on Windows, GCC 9+ or Clang 10+ on Linux)
- CMake >= 3.20
- Git (used by CMake FetchContent to download Catch2 for unit tests)

### Windows (MSVC)
```powershell
cmake -B build
cmake --build build --config Release
```

### Ubuntu / Linux (GCC)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Running the Demo

On Windows:
```powershell
.\build\Release\asciiforge_demo.exe
```

On Linux or macOS:
```bash
./build/asciiforge_demo
```

Headless, without a terminal (prints the last frame):
```bash
./build/asciiforge_demo --replay "ddddssssq"
```
Each character is one 60 Hz tick: `w`/`a`/`s`/`d` move, `q` quits, `.` waits.

### Controls
| Key | Action |
| --- | --- |
| `W`, `A`, `S`, `D` or `Arrow Keys` | Move Player (`@`) |
| `Q` or `Esc` | Quit Demo |

## Running Tests

Unit tests are built using Catch2 and can be executed via CTest or directly:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

Direct binary execution:
```powershell
.\build\Release\asciiforge_tests.exe
```

Pseudo-terminal test of the POSIX backend (Linux/macOS):
```bash
python3 tools/pty_smoke.py build/asciiforge_demo
```

## Roadmap

- Handle terminal resize (SIGWINCH / console buffer events)
- UTF-8 glyphs and wide characters in cells
- Entity interpolation using the loop's `alpha`

## License

MIT License. See [LICENSE](LICENSE) for details.
