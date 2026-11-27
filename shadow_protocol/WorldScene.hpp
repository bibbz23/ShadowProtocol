#pragma once
#include "game_system.hpp"
#include "shadow/World.hpp"
#include <filesystem>
#include <optional>
#include <vector>

// The game scene uses the practical engine's update and rendering loop.
class WorldScene : public Scene {
public:
    enum class PlayerMode { Walk, Sprint, Crouch };

    explicit WorldScene(std::filesystem::path levelPath);
    void load() override;
    void update(const float& dt) override;
    void render() override;
    void unload() override;

    shadow::World& world() { return world_.value(); }
    const shadow::Rect& playerBody() const { return player_; }
    PlayerMode playerMode() const { return playerMode_; }
    const std::vector<shadow::Rect>& guardBodies() const { return guards_; }
private:
    void resetActors();
    void interactWithDoor();
    void step(float dt);
    std::filesystem::path levelPath_;
    std::optional<shadow::World> world_;
    shadow::Rect player_{};
    PlayerMode playerMode_ = PlayerMode::Walk;
    std::vector<shadow::Rect> guards_;
    float accumulator_ = 0.f;
    bool interactHeld_ = false, resetHeld_ = false;
};
