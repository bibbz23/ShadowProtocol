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
sf::View worldView(const shadow::World& world) {
    return sf::View(sf::FloatRect(0.f, 0.f, world.width(), world.height()));
}
void drawRing(sf::RenderWindow& window, shadow::Vec2 point, float radius, sf::Color colour) {
    sf::CircleShape ring(radius, 48);
    ring.setOrigin(radius, radius);
    ring.setPosition(point.x, point.y);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineColor(colour);
    ring.setOutlineThickness(1.4f);
    window.draw(ring);
}
}
WorldScene::WorldScene(std::filesystem::path levelPath,
                       std::optional<shadow::MissionRequirements> requirements,
                       shadow::EmitterSettings emitterSettings)
    : levelPath_(std::move(levelPath)), requirements_(requirements), feedback_(emitterSettings) {}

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
    feedback_.reset();
    interactionTime_ = 0.f;
    cooldownDenied_ = false;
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

void WorldScene::setNoiseCallback(std::function<void(const shadow::NoiseEvent&)> callback) {
    noiseCallback_ = std::move(callback);
}

void WorldScene::setFeedbackCallback(FeedbackCallback callback) {
    feedbackCallback_ = std::move(callback);
}

shadow::ThrowResult WorldScene::throwDistraction(shadow::Vec2 aim) {
    if (!mission_ || !mission_->isRunning()) return shadow::ThrowResult::Ignored;
    const auto result = feedback_.throwEmitter(shadow::center(player_), aim);
    if (result == shadow::ThrowResult::Ignored) return result;
    cooldownDenied_ = result == shadow::ThrowResult::OnCooldown;
    if (feedbackCallback_)
        feedbackCallback_(cooldownDenied_ ? FeedbackEvent::ThrowOnCooldown : FeedbackEvent::DistractionThrown, nullptr);
    return result;
}

void WorldScene::interact() {
    auto bodies = guards_;
    // A closing door must not overlap an emitter still in flight.
    if (const auto& projectile = feedback_.projectile()) bodies.push_back(*projectile);
    lastInteraction_ = mission_->interact(player_, bodies);
    interactionTime_ = 1.3f;
    if (!feedbackCallback_) return;
    switch (lastInteraction_) {
    case shadow::InteractionResult::KeycardCollected: feedbackCallback_(FeedbackEvent::KeycardCollected, nullptr); break;
    case shadow::InteractionResult::DriveCollected: feedbackCallback_(FeedbackEvent::DriveCollected, nullptr); break;
    case shadow::InteractionResult::KeycardRequired: feedbackCallback_(FeedbackEvent::KeycardRequired, nullptr); break;
    case shadow::InteractionResult::DoorOccupied: feedbackCallback_(FeedbackEvent::DoorOccupied, nullptr); break;
    default: break;
    }
}

void WorldScene::publishNoise() {
    for (const auto& event : feedback_.noiseEvents()) {
        if (event.id <= lastNoiseId_) continue;
        lastNoiseId_ = event.id;
        if (noiseCallback_) noiseCallback_(event);
        if (feedbackCallback_) {
            feedbackCallback_(FeedbackEvent::NoiseGenerated, &event);
            if (event.source == shadow::NoiseSource::Distraction)
                feedbackCallback_(FeedbackEvent::DistractionLanded, &event);
        }
    }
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
    const auto previous = shadow::center(player_);
    player_ = world().move(player_, movement(Key::A, Key::D, Key::W, Key::S, playerSpeed * dt));
    // Temporary manual guard control allows both actor collision paths to be tested.
    if (!guards_.empty())
        guards_.front() = world().move(guards_.front(),
            movement(Key::Left, Key::Right, Key::Up, Key::Down, guardSpeed * dt));
    feedback_.step(dt, world(), previous, shadow::center(player_), playerMode_);
    publishNoise();
}
void WorldScene::update(const float& dt) {
    auto& window = Renderer::get_window();
    if (!window.hasFocus()) {
        accumulator_ = 0.f;
        // A key already held on refocus must be released before it can trigger an action.
        interactHeld_ = resetHeld_ = pauseHeld_ = throwHeld_ = true;
        return;
    }
    const bool interactDown = Key::isKeyPressed(Key::E);
    const bool reset = Key::isKeyPressed(Key::R);
    const bool pause = Key::isKeyPressed(Key::P);
    const bool throwDown = sf::Mouse::isButtonPressed(sf::Mouse::Right);
    const bool interactPressed = interactDown && !interactHeld_;
    const bool resetPressed = reset && !resetHeld_;
    const bool pausePressed = pause && !pauseHeld_;
    interactHeld_ = interactDown;
    resetHeld_ = reset;
    const bool throwPressed = throwDown && !throwHeld_;
    pauseHeld_ = pause;
    throwHeld_ = throwDown;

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
    feedback_.advanceCooldown(dt);
    interactionTime_ = std::max(0.f, interactionTime_ - dt);
    if (interactPressed) interact();
    if (throwPressed) {
        const auto aim = window.mapPixelToCoords(sf::Mouse::getPosition(window), worldView(world()));
        throwDistraction({aim.x, aim.y});
    }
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
        if (interactionTime_ > 0.f) {
            if (lastInteraction_ == InteractionResult::KeycardCollected) title += " | Keycard collected";
            if (lastInteraction_ == InteractionResult::DriveCollected) title += " | Drive collected";
            if (lastInteraction_ == InteractionResult::KeycardRequired) title += " | Locked door: keycard required";
            if (lastInteraction_ == InteractionResult::DoorOccupied) title += " | Doorway occupied";
        }
        const auto cooldown = feedback_.cooldownRemaining();
        if (cooldown > 0.f) {
            title += cooldownDenied_ ? " | Emitter recharging: " : " | Emitter: ";
            title += std::to_string(static_cast<int>(std::ceil(cooldown))) + "s";
        } else if (feedback_.projectile()) {
            title += " | Emitter in flight";
        } else if (levelInfo_ == &shadow::levels.front() && !status.hasKeycard && interactionTime_ == 0.f) {
            title += " | WASD, Shift sprint, Ctrl crouch, E interact, RMB throw";
        }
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
    window.setView(worldView(world()));
    drawRect(window, {0, 0, world().width(), world().height()}, sf::Color(24, 29, 38));
    if (const auto& zone = world().extractionZone())
        drawRect(window, *zone, missionStatus().extractionAvailable
            ? sf::Color(70, 200, 95) : sf::Color(65, 85, 65));
    for (const auto& event : feedback_.noiseEvents()) {
        const bool distraction = event.source == shadow::NoiseSource::Distraction;
        const auto alpha = static_cast<sf::Uint8>(std::min(1.f, event.remainingSeconds / 0.2f) *
                                                 (distraction ? 200.f : 90.f));
        drawRing(window, event.position, event.radius,
                 distraction ? sf::Color(235, 90, 210, alpha) : sf::Color(100, 205, 235, alpha));
        if (distraction) drawRect(window, shadow::centeredBody(event.position, 8.f, 8.f), sf::Color(235, 90, 210));
    }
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
    if (interactionTime_ > 0.f) {
        const auto alpha = static_cast<sf::Uint8>(std::min(1.f, interactionTime_ / 0.4f) * 200.f);
        if (lastInteraction_ == shadow::InteractionResult::KeycardCollected)
            drawRing(window, shadow::center(player_), 16.f, sf::Color(250, 210, 80, alpha));
        if (lastInteraction_ == shadow::InteractionResult::DriveCollected)
            drawRing(window, shadow::center(player_), 16.f, sf::Color(175, 110, 235, alpha));
    }
    if (const auto& projectile = feedback_.projectile())
        drawRect(window, *projectile, sf::Color(238, 125, 220));
    Scene::render();
}
void WorldScene::unload() {
    guards_.clear();
    mission_.reset();
    resetEnemies_ = {};
    feedback_.reset();
    noiseCallback_ = {};
    feedbackCallback_ = {};
    windowTitle_.clear();
    lastInteraction_ = shadow::InteractionResult::None;
    Scene::unload();
}
