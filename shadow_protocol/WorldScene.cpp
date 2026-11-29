#include "WorldScene.hpp"
#include "renderer.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace {
constexpr float stepTime = 1.f / 60.f;
constexpr float actorSize = 20.f;
constexpr float walkSpeed = 150.f;
constexpr float sprintSpeed = 240.f;
constexpr float crouchSpeed = 75.f;
constexpr float guardSpeed = 150.f;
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
WorldScene::WorldScene(std::filesystem::path levelPath,
                       std::optional<shadow::MissionRequirements> requirements)
    : levelPath_(std::move(levelPath)), requirements_(requirements) {}

std::shared_ptr<WorldScene> WorldScene::selectLevel(std::string_view id,
                                                   const std::filesystem::path& levelsDirectory) {
    const auto* info = shadow::findLevel(id);
    if (!info) throw std::invalid_argument("Unknown mission: " + std::string(id));

    auto next = std::make_shared<WorldScene>(levelsDirectory / info->mapFile, info->requirements);
    next->levelInfo_ = info;
    next->load();
    auto previous = GameSystem::get_active_scene();
    if (previous) previous->unload();
    GameSystem::set_active_scene(next);
    return next;
}

void WorldScene::load() {
    mission_.emplace(shadow::World::load(levelPath_), requirements_);
    resetActors();
}

void WorldScene::resetActors() {
    player_ = shadow::centeredBody(world().playerSpawn(), actorSize, actorSize);
    playerMode_ = PlayerMode::Walk;
    guards_.clear();
    for (auto spawn : world().guardSpawns())
        guards_.push_back(shadow::centeredBody(spawn, actorSize, actorSize));
    accumulator_ = 0.f;
}

void WorldScene::restartMission() {
    mission_.value().reset();
    resetActors();
    lastInteraction_ = shadow::InteractionResult::None;
    if (resetEnemies_) resetEnemies_();
}

void WorldScene::setMissionPaused(bool paused) {
    if (missionStatus().paused != paused) {
        mission_.value().setPaused(paused);
        accumulator_ = 0.f;
    }
}

void WorldScene::reportPlayerCaught() { mission_.value().reportPlayerCaught(); }

void WorldScene::setEnemyResetCallback(std::function<void()> callback) {
    resetEnemies_ = std::move(callback);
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
        interactHeld_ = resetHeld_ = pauseHeld_ = true;
        return;
    }
    const bool interact = Key::isKeyPressed(Key::E);
    const bool reset = Key::isKeyPressed(Key::R);
    const bool pause = Key::isKeyPressed(Key::P);
    const bool interactPressed = interact && !interactHeld_;
    const bool resetPressed = reset && !resetHeld_;
    const bool pausePressed = pause && !pauseHeld_;
    interactHeld_ = interact;
    resetHeld_ = reset;
    pauseHeld_ = pause;

    if (resetPressed) {
        restartMission();
        return;
    }
    if (pausePressed) {
        setMissionPaused(!missionStatus().paused);
        return;
    }
    auto& mission = mission_.value();
    if (!mission.isRunning()) return;
    if (interactPressed) lastInteraction_ = mission.interact(player_, guards_);
    // The mission clock counts active frame time, including time dropped by the simulation cap.
    mission.advanceTime(dt);
    // Lab 9 supplies elapsed time; keep collision simulation on a fixed step.
    accumulator_ += std::clamp(dt, 0.f, 0.25f);
    while (accumulator_ >= stepTime && mission.isRunning()) {
        step(stepTime);
        accumulator_ -= stepTime;
        mission.checkExtraction(player_);
    }
    // Stop this frame as well if an enemy entity reports a catch during its update.
    for (const auto& entity : get_entities()) {
        if (!mission.isRunning()) break;
        entity->update(dt);
    }
}

void WorldScene::updateWindowTitle(sf::RenderWindow& window) {
    using shadow::MissionObjective;
    using shadow::MissionOutcome;
    using shadow::InteractionResult;
    const auto status = missionStatus();
    std::string title = levelInfo_ ? levelInfo_->name : "Shadow Protocol";
    if (status.outcome == MissionOutcome::Completed) title += " - Mission complete";
    else if (status.outcome == MissionOutcome::Failed) title += " - Player caught";
    else if (status.paused) title += " - Paused";
    else {
        switch (status.objective) {
        case MissionObjective::CollectKeycard: title += " - Collect the keycard"; break;
        case MissionObjective::CollectDrive: title += " - Collect the encrypted drive"; break;
        case MissionObjective::ReachExtraction: title += " - Reach extraction"; break;
        case MissionObjective::None: break;
        }
        if (lastInteraction_ == InteractionResult::KeycardRequired) title += " | Locked door: keycard required";
        if (lastInteraction_ == InteractionResult::DoorOccupied) title += " | Doorway occupied";
        if (levelInfo_ == &shadow::levels.front() && !status.hasKeycard)
            title += " | WASD move, Shift sprint, Ctrl crouch, E interact";
    }
    if (title != windowTitle_) {
        window.setTitle(title);
        windowTitle_ = std::move(title);
    }
}
void WorldScene::render() {
    auto& window = Renderer::get_window();
    updateWindowTitle(window);
    // Use the engine's window; preserve the logical level coordinates at any test window size.
    window.setView(sf::View(sf::FloatRect(0.f, 0.f, world().width(), world().height())));
    drawRect(window, {0, 0, world().width(), world().height()}, sf::Color(24, 29, 38));
    if (const auto& zone = world().extractionZone())
        drawRect(window, *zone, missionStatus().extractionAvailable
            ? sf::Color(70, 200, 95) : sf::Color(65, 85, 65));
    for (const auto& object : world().obstacles()) {
        sf::Color colour(85, 94, 110);
        if (object.kind == shadow::Kind::Crate) colour = sf::Color(145, 94, 50);
        if (object.kind == shadow::Kind::Cabinet) colour = sf::Color(49, 67, 98);
        if (object.kind == shadow::Kind::Door) colour = object.open ? sf::Color(50, 110, 70) : sf::Color(240, 180, 55);
        if (object.locked) colour = sf::Color(170, 75, 105);
        drawRect(window, object.bounds, colour);
        if (object.kind == shadow::Kind::Cabinet)
            drawRect(window, {object.bounds.x + 5.f, object.bounds.y + 5.f, 8.f, 2.f}, sf::Color(91, 155, 209));
    }
    if (levelInfo_ == &shadow::levels.front()) {
        for (const auto& patrol : world().patrols())
            for (const auto waypoint : patrol.waypoints)
                drawRect(window, shadow::centeredBody(waypoint, 5.f, 5.f), sf::Color(96, 64, 98));
    }
    for (const auto& camera : world().cameras()) {
        drawRect(window, shadow::centeredBody(camera.position, 12.f, 12.f), sf::Color(179, 86, 148));
        const shadow::Vec2 tip{camera.position.x + 8.f * camera.facing.x,
                               camera.position.y + 8.f * camera.facing.y};
        drawRect(window, shadow::centeredBody(tip, 5.f, 5.f), sf::Color(229, 151, 198));
    }
    for (const auto& pickup : mission_.value().remainingPickups())
        drawRect(window, pickup.bounds, pickup.kind == shadow::PickupKind::Keycard
            ? sf::Color(250, 210, 80) : sf::Color(175, 110, 235));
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
    mission_.reset();
    resetEnemies_ = {};
    windowTitle_.clear();
    lastInteraction_ = shadow::InteractionResult::None;
    Scene::unload();
}
