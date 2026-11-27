#include "WorldScene.hpp"
#include "renderer.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr float stepTime = 1.f / 60.f;
constexpr float actorSize = 20.f;
constexpr float speed = 150.f;
using Key = sf::Keyboard;
shadow::Vec2 movement(Key::Key left, Key::Key right, Key::Key up, Key::Key down, float dt) {
    float x = float(Key::isKeyPressed(right)) - float(Key::isKeyPressed(left));
    float y = float(Key::isKeyPressed(down)) - float(Key::isKeyPressed(up));
    float length = std::sqrt(x*x + y*y);
    if (length > 0.f) { x /= length; y /= length; }
    return {x*speed*dt, y*speed*dt};
}
void drawRect(sf::RenderWindow& window, shadow::Rect r, sf::Color colour) {
    sf::RectangleShape shape({r.w, r.h});
    shape.setPosition(r.x, r.y);
    shape.setFillColor(colour);
    window.draw(shape);
}
}
WorldScene::WorldScene(std::filesystem::path levelPath) : levelPath_(std::move(levelPath)) {}
void WorldScene::load() {
    world_ = shadow::World::load(levelPath_);
    resetActors();
}
void WorldScene::resetActors() {
    world().resetDoors();
    player_ = shadow::centeredBody(world().playerSpawn(), actorSize, actorSize);
    guards_.clear();
    for (auto spawn : world().guardSpawns())
        guards_.push_back(shadow::centeredBody(spawn, actorSize, actorSize));
    accumulator_ = 0.f;
}
void WorldScene::toggleDoor() {
    auto actors = guards_;
    actors.push_back(player_);
    // Test shortcut: toggle the first door. Keycard rules belong to P3.
    for (std::size_t i = 0; i < world().obstacles().size(); ++i) {
        const auto& object = world().obstacles()[i];
        if (object.kind == shadow::Kind::Door) {
            world().setDoorOpen(i, !object.open, actors);
            break;
        }
    }
}
void WorldScene::step(float dt) {
    player_ = world().move(player_, movement(Key::A, Key::D, Key::W, Key::S, dt));
    // Temporary manual guard control allows both actor collision paths to be tested.
    if (!guards_.empty())
        guards_.front() = world().move(guards_.front(), movement(Key::Left, Key::Right, Key::Up, Key::Down, dt));
}
void WorldScene::update(const float& dt) {
    auto& window = Renderer::get_window();
    if (!window.hasFocus()) { accumulator_ = 0.f; return; }
    const bool door = Key::isKeyPressed(Key::E), reset = Key::isKeyPressed(Key::R);
    if (reset && !resetHeld_) resetActors();
    if (door && !doorHeld_) toggleDoor();
    doorHeld_ = door;
    resetHeld_ = reset;
    // Lab 9 supplies elapsed time; keep collision simulation on a fixed step.
    accumulator_ += std::clamp(dt, 0.f, 0.25f);
    while (accumulator_ >= stepTime) {
        step(stepTime);
        accumulator_ -= stepTime;
    }
    Scene::update(dt);
}
void WorldScene::render() {
    auto& window = Renderer::get_window();
    // Use the engine's window; preserve the logical level coordinates at any test window size.
    window.setView(sf::View(sf::FloatRect(0.f, 0.f, world().width(), world().height())));
    drawRect(window, {0, 0, world().width(), world().height()}, sf::Color(24, 29, 38));
    for (const auto& object : world().obstacles()) {
        sf::Color colour(85, 94, 110);
        if (object.kind == shadow::Kind::Crate) colour = sf::Color(145, 94, 50);
        if (object.kind == shadow::Kind::Door) colour = object.open ? sf::Color(50, 110, 70) : sf::Color(240, 180, 55);
        drawRect(window, object.bounds, colour);
    }
    for (auto guard : guards_) {
        // Orange means clear line of sight (no angle/distance check yet).
        bool clear = world().clearSight(shadow::center(guard), shadow::center(player_));
        drawRect(window, guard, clear ? sf::Color(255, 140, 50) : sf::Color(185, 55, 65));
    }
    drawRect(window, player_, sf::Color(45, 210, 220));
    Scene::render();
}
void WorldScene::unload() {
    guards_.clear();
    world_.reset();
    Scene::unload();
}
