#pragma once

#include "asciiforge/buffer.hpp"
#include "asciiforge/entity.hpp"
#include "asciiforge/map.hpp"

#include <string>
#include <vector>

namespace asciiforge {

struct WorldConfig {
    // Fixed updates between enemy steps (15 at 60 Hz = 4 steps per second).
    int enemy_step_ticks{15};
    // Fixed updates a status message stays on screen.
    int status_ticks{180};
};

// The demo's game rules, separated from the terminal and the clock so they can be
// driven tick by tick in tests and in headless replays.
class World {
public:
    explicit World(TileMap map, WorldConfig config = {});

    enum class TickResult { Continue, Quit };

    // Applies the keys pressed since the last tick, then advances enemies.
    // Collisions are checked after every individual move, so a player and an
    // enemy can never swap cells and pass through each other.
    TickResult tick(const std::vector<Key>& keys);

    // Draws map, entities, HUD and status line into `buffer` (which must be at
    // least map.width() x map.height() + 2). `fps` is shown in the HUD when >= 0.
    void draw(ScreenBuffer& buffer, double fps = -1.0) const;

    const TileMap& map() const noexcept { return map_; }
    const Player& player() const noexcept { return player_; }
    const std::vector<Enemy>& enemies() const noexcept { return enemies_; }
    const std::string& status() const noexcept { return status_; }
    int caught_count() const noexcept { return player_.reset_count(); }
    long long ticks() const noexcept { return ticks_; }

private:
    bool resolve_collision();
    void set_status(std::string text);

    TileMap map_;
    WorldConfig config_;
    Player player_;
    std::vector<Enemy> enemies_;
    std::string status_;
    int status_ticks_left_{0};
    int enemy_tick_counter_{0};
    long long ticks_{0};
};

} // namespace asciiforge
