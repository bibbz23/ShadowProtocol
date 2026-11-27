#pragma once
#include "game_system.hpp"
#include "shadow/World.hpp"
#include <filesystem>
#include <optional>
#include <vector>

// The game scene uses the practical engine's update and rendering loop.
class WorldScene : public Scene {
public:
    explicit WorldScene(std::filesystem::path levelPath);
    void load() override;
    void update(const float& dt) override;
    void render() override;
    void unload() override;

    shadow::World& world() { return world_.value(); }
    const shadow::Rect& playerBody() const { return player_; }
    const std::vector<shadow::Rect>& guardBodies() const { return guards_; }
private:
    void resetActors();
    void toggleDoor();
    void step(float dt);
    std::filesystem::path levelPath_;
    std::optional<shadow::World> world_;
    shadow::Rect player_{};
    std::vector<shadow::Rect> guards_;
    float accumulator_ = 0.f;
    bool doorHeld_ = false, resetHeld_ = false;
};
