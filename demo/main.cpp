// asciiforge demo: one room, a player (@) and patrolling enemies (E).
//
//   asciiforge_demo [map.txt]                  play in the terminal
//   asciiforge_demo --replay KEYS [options]    run headless and print the last frame
//
// In replay mode each character of KEYS is one 60 Hz tick: w/a/s/d move, q quits,
// '.' presses nothing. The run uses no clock and no terminal, so it is deterministic;
// CI uses it as a smoke test and docs/demo.gif is rendered from its --frames output.
//   --map PATH       map file (default: the built-in room)
//   --frames PATH    write every Nth frame as text + colour rows for tools/render_gif.py
//   --every N        frame interval for --frames (default 4)

#include "asciiforge/buffer.hpp"
#include "asciiforge/game_loop.hpp"
#include "asciiforge/map.hpp"
#include "asciiforge/terminal.hpp"
#include "asciiforge/world.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace asciiforge;

static const char* const EMBEDDED_ROOM =
    "########################################\n"
    "#@........#............................#\n"
    "#.........#.........E..................#\n"
    "#.........#............................#\n"
    "#.........#...........##################\n"
    "#.........#...........#................#\n"
    "#.........#############................#\n"
    "#......................................#\n"
    "#......................................#\n"
    "#..................E...................#\n"
    "#......................................#\n"
    "########################################\n";

namespace {

MapLoadResult load_map(const std::string& explicit_path) {
    if (!explicit_path.empty()) {
        return MapLoader::from_file(explicit_path);
    }
    for (const char* candidate : {"maps/room1.txt", "demo/maps/room1.txt", "../demo/maps/room1.txt"}) {
        if (fs::exists(candidate)) {
            MapLoadResult r = MapLoader::from_file(candidate);
            if (r.success) {
                return r;
            }
        }
    }
    return MapLoader::from_string(EMBEDDED_ROOM);
}

std::vector<Key> keys_for(char c) {
    if (c == '.') {
        return {};
    }
    return {key_from_char(c)};
}

void dump_frame(std::ostream& out, const ScreenBuffer& buf) {
    out << "frame\n";
    for (int y = 0; y < buf.height(); ++y) {
        for (int x = 0; x < buf.width(); ++x) {
            out << buf.get(x, y).ch;
        }
        out << '\n';
    }
    static const char* const hex = "0123456789abcdefg";
    for (int y = 0; y < buf.height(); ++y) {
        for (int x = 0; x < buf.width(); ++x) {
            out << hex[static_cast<int>(buf.get(x, y).fg)];
        }
        out << '\n';
    }
}

int replay(World& world, const std::string& script, const std::string& frames_path, int every) {
    ScreenBuffer buf(std::max(world.map().width(), 80), world.map().height() + 2);
    std::ofstream frames;
    if (!frames_path.empty()) {
        frames.open(frames_path);
        if (!frames) {
            std::cerr << "cannot write " << frames_path << "\n";
            return 1;
        }
    }
    for (size_t i = 0; i < script.size(); ++i) {
        if (world.tick(keys_for(script[i])) == World::TickResult::Quit) {
            break;
        }
        if (frames && i % static_cast<size_t>(every) == 0) {
            world.draw(buf);
            dump_frame(frames, buf);
        }
    }
    world.draw(buf);
    for (int y = 0; y < buf.height(); ++y) {
        std::string row;
        for (int x = 0; x < buf.width(); ++x) {
            row += buf.get(x, y).ch;
        }
        row.erase(row.find_last_not_of(' ') + 1);
        std::cout << row << '\n';
    }
    std::cout << "ticks=" << world.ticks() << " caught=" << world.caught_count() << '\n';
    return 0;
}

int play(World& world) {
    auto terminal = create_platform_terminal();
    if (!terminal->init()) {
        std::cerr << "asciiforge_demo needs an interactive terminal (stdin and stdout must be a TTY).\n"
                     "For a headless run use: asciiforge_demo --replay ddddssss\n";
        return 1;
    }

    ScreenBuffer current(std::max(world.map().width(), 80), world.map().height() + 2);
    ScreenBuffer previous;  // empty: the first diff is a full redraw
    GameLoop loop;
    std::vector<Key> pending;

    loop.run(
        [&](double) -> bool {
            for (Key k = terminal->poll_key(); k != Key::None; k = terminal->poll_key()) {
                pending.push_back(k);
            }
            const bool keep_going = world.tick(pending) == World::TickResult::Continue;
            pending.clear();
            return keep_going;
        },
        [&](double) {
            world.draw(current, loop.fps());
            const std::string ansi = render_diff_to_ansi(compute_diff(current, previous));
            if (!ansi.empty()) {
                terminal->write(ansi);
                terminal->flush();
            }
            previous = current;
        });

    terminal->shutdown();
    std::cout << "Thanks for playing asciiforge! Caught " << world.caught_count() << " time(s), ended at ("
              << world.player().position().x << "," << world.player().position().y << ").\n";
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    std::string map_path;
    std::string script;
    std::string frames_path;
    int every = 4;
    bool replay_mode = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) {
                std::cerr << arg << " needs a value\n";
                std::exit(2);
            }
            return argv[++i];
        };
        if (arg == "--replay") {
            replay_mode = true;
            script = next();
        } else if (arg == "--map") {
            map_path = next();
        } else if (arg == "--frames") {
            frames_path = next();
        } else if (arg == "--every") {
            every = std::max(1, std::atoi(next().c_str()));
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "usage: asciiforge_demo [MAP] | --replay KEYS [--map MAP] [--frames OUT] [--every N]\n";
            return 0;
        } else {
            map_path = arg;
        }
    }

    MapLoadResult map = load_map(map_path);
    if (!map.success) {
        std::cerr << "Failed to load map: " << map.error << '\n';
        return 1;
    }
    World world(map.map);
    return replay_mode ? replay(world, script, frames_path, every) : play(world);
}
