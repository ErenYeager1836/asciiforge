#include <catch2/catch_test_macros.hpp>

#include "asciiforge/world.hpp"

using namespace asciiforge;

namespace {
World make_world(const char* map_text, WorldConfig cfg = {}) {
    MapLoadResult r = MapLoader::from_string(map_text);
    REQUIRE(r.success);
    return World(r.map, cfg);
}
} // namespace

TEST_CASE("World: player and enemy cannot swap cells and pass through each other", "[world]") {
    // Enemy at x=3 bounces off the wall at x=4 and walks back to x=2 on the same tick
    // the player steps from x=2 to x=3. The old demo moved both and only then compared
    // positions, (3,1) vs (2,1), so the two swapped cells without a hit.
    World world = make_world(
        "######\n"
        "#@.E##\n"
        "######\n",
        WorldConfig{2, 180});

    world.tick({Key::D});  // player -> (2,1); enemy waits
    REQUIRE(world.caught_count() == 0);
    world.tick({Key::D});  // player -> (3,1) while the enemy turns to (2,1)

    CHECK(world.caught_count() == 1);
    CHECK(world.player().position() == world.map().player_start());
}

TEST_CASE("World: enemy walking onto a standing player catches them", "[world]") {
    World world = make_world(
        "######\n"
        "#.E.@#\n"
        "######\n",
        WorldConfig{1, 180});

    world.tick({});  // enemy (2,1) -> (3,1)
    CHECK(world.caught_count() == 0);
    world.tick({});  // enemy (3,1) -> (4,1) == player
    CHECK(world.caught_count() == 1);
}

TEST_CASE("World: enemies move every enemy_step_ticks updates", "[world]") {
    World world = make_world(
        "#######\n"
        "#@..E.#\n"
        "#######\n",
        WorldConfig{3, 180});
    world.tick({});
    world.tick({});
    CHECK(world.enemies().front().position() == Point{4, 1});
    world.tick({});
    CHECK(world.enemies().front().position() == Point{5, 1});
}

TEST_CASE("World: Q and Escape quit, other keys continue", "[world]") {
    World world = make_world("###\n#@#\n###\n");
    CHECK(world.tick({Key::Other}) == World::TickResult::Continue);
    CHECK(world.tick({Key::Q}) == World::TickResult::Quit);
    CHECK(world.tick({Key::Escape}) == World::TickResult::Quit);
}

TEST_CASE("World: status message expires after status_ticks", "[world]") {
    World world = make_world("###\n#@#\n###\n", WorldConfig{15, 2});
    CHECK_FALSE(world.status().empty());
    world.tick({});
    CHECK_FALSE(world.status().empty());
    world.tick({});
    CHECK(world.status().empty());
}

TEST_CASE("World: draw renders map, entities and HUD", "[world]") {
    World world = make_world("#####\n#@.E#\n#####\n");
    ScreenBuffer buf(80, 5);
    world.draw(buf);
    CHECK(buf.get(1, 1).ch == '@');
    CHECK(buf.get(3, 1).ch == 'E');
    CHECK(buf.get(0, 0).ch == '#');
    CHECK(buf.get(0, 3).ch == 'P');  // "Pos: ..."
}
