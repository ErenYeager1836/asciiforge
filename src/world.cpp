#include "asciiforge/world.hpp"

#include "asciiforge/collision.hpp"

#include <cstdio>
#include <utility>

namespace asciiforge {

World::World(TileMap map, WorldConfig config)
    : map_(std::move(map)),
      config_(config),
      player_(map_.player_start()) {
    for (const auto& start : map_.enemy_starts()) {
        enemies_.emplace_back(start, Vec2{1, 0});
    }
    set_status("Welcome to asciiforge! Use WASD or Arrows to move. Q to quit.");
}

void World::set_status(std::string text) {
    status_ = std::move(text);
    status_ticks_left_ = config_.status_ticks;
}

bool World::resolve_collision() {
    for (const auto& enemy : enemies_) {
        if (check_overlap(player_.position(), enemy.position())) {
            player_.reset_to_start();
            player_.increment_resets();
            set_status("OUCH! Caught by an enemy! Reset to start.");
            return true;
        }
    }
    return false;
}

World::TickResult World::tick(const std::vector<Key>& keys) {
    ++ticks_;
    for (Key key : keys) {
        if (key == Key::Q || key == Key::Escape) {
            return TickResult::Quit;
        }
        if (player_.handle_key(map_, key)) {
            // Walking into an enemy counts, even if that enemy is about to move away.
            resolve_collision();
        }
    }

    if (status_ticks_left_ > 0 && --status_ticks_left_ == 0) {
        status_.clear();
    }

    if (config_.enemy_step_ticks > 0 && ++enemy_tick_counter_ >= config_.enemy_step_ticks) {
        enemy_tick_counter_ = 0;
        for (auto& enemy : enemies_) {
            enemy.update(map_);
        }
        resolve_collision();
    }
    return TickResult::Continue;
}

void World::draw(ScreenBuffer& buffer, double fps) const {
    buffer.clear();
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.is_wall(x, y)) {
                buffer.set(x, y, '#', Color::BrightBlue);
            } else {
                buffer.set(x, y, '.', Color::BrightBlack);
            }
        }
    }
    for (const auto& enemy : enemies_) {
        buffer.set(enemy.position().x, enemy.position().y, 'E', Color::BrightRed);
    }
    buffer.set(player_.position().x, player_.position().y, '@', Color::BrightYellow);

    char hud[160];
    if (fps >= 0.0) {
        std::snprintf(hud, sizeof hud, "Pos: (%d,%d) | Enemies: %zu | Resets: %d | FPS: %.1f | [WASD/Arrows] Move [Q] Quit",
                      player_.position().x, player_.position().y, enemies_.size(), caught_count(), fps);
    } else {
        std::snprintf(hud, sizeof hud, "Pos: (%d,%d) | Enemies: %zu | Resets: %d | [WASD/Arrows] Move [Q] Quit",
                      player_.position().x, player_.position().y, enemies_.size(), caught_count());
    }
    buffer.write_string(0, map_.height(), hud, Color::BrightWhite);
    if (!status_.empty()) {
        buffer.write_string(0, map_.height() + 1, status_, Color::BrightYellow);
    }
}

} // namespace asciiforge
