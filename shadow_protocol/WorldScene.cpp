#include "WorldScene.hpp"
#include "renderer.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr float stepTime = 1.f / 60.f;
constexpr float actorSize = 20.f;
constexpr float walkSpeed = 150.f;
constexpr float sprintSpeed = 240.f;
constexpr float crouchSpeed = 75.f;
constexpr float guardSpeed = 150.f;
constexpr float interactionRange = 24.f;
using Key = sf::Keyboard;
shadow::Vec2 movement(Key::Key left, Key::Key right, Key::Key up, Key::Key down, float distance) {
    float x = float(Key::isKeyPressed(right)) - float(Key::isKeyPressed(left));
    float y = float(Key::isKeyPressed(down)) - float(Key::isKeyPressed(up));
    float length = std::sqrt(x*x + y*y);
    if (length > 0.f) { x /= length; y /= length; }
    return {x * distance, y * distance};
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
    playerMode_ = PlayerMode::Walk;
    guards_.clear();
    for (auto spawn : world().guardSpawns())
        guards_.push_back(shadow::centeredBody(spawn, actorSize, actorSize));
    accumulator_ = 0.f;
}
void WorldScene::interactWithDoor() {
    const auto door = world().nearbyDoor(shadow::center(player_), interactionRange);
    if (!door) return;

    auto actors = guards_;
    actors.push_back(player_);
    world().setDoorOpen(*door, !world().obstacles()[*door].open, actors);
}
void WorldScene::step(float dt) {
    const bool crouch = Key::isKeyPressed(Key::LControl) || Key::isKeyPressed(Key::RControl);
    const bool sprint = Key::isKeyPressed(Key::LShift) || Key::isKeyPressed(Key::RShift);
    float playerSpeed = walkSpeed;
    playerMode_ = PlayerMode::Walk;
    if (crouch) {
        playerSpeed = crouchSpeed;
        playerMode_ = PlayerMode::Crouch;
    } else if (sprint) {
        playerSpeed = sprintSpeed;
        playerMode_ = PlayerMode::Sprint;
    }
    player_ = world().move(player_, movement(Key::A, Key::D, Key::W, Key::S, playerSpeed * dt));
    // Temporary manual guard control allows both actor collision paths to be tested.
    if (!guards_.empty())
        guards_.front() = world().move(guards_.front(),
            movement(Key::Left, Key::Right, Key::Up, Key::Down, guardSpeed * dt));
}
void WorldScene::update(const float& dt) {
    auto& window = Renderer::get_window();
    if (!window.hasFocus()) {
        accumulator_ = 0.f;
        // A key already held on refocus must be released before it can trigger an action.
        interactHeld_ = resetHeld_ = true;
        return;
    }
    const bool interact = Key::isKeyPressed(Key::E);
    const bool reset = Key::isKeyPressed(Key::R);
    if (reset && !resetHeld_) resetActors();
    else if (interact && !interactHeld_) interactWithDoor();
    interactHeld_ = interact;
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
    sf::Color playerColour(45, 210, 220);
    if (playerMode_ == PlayerMode::Crouch) playerColour = sf::Color(60, 130, 180);
    if (playerMode_ == PlayerMode::Sprint) playerColour = sf::Color(120, 245, 255);
    drawRect(window, player_, playerColour);
    Scene::render();
}
void WorldScene::unload() {
    guards_.clear();
    world_.reset();
    Scene::unload();
}
