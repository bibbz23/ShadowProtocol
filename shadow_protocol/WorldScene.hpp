#pragma once
#include "game_system.hpp"
#include "shadow/Levels.hpp"
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// The game scene uses the practical engine's update and rendering loop.
class WorldScene : public Scene {
public:
    enum class PlayerMode { Walk, Sprint, Crouch };

    explicit WorldScene(std::filesystem::path levelPath,
                        std::optional<shadow::MissionRequirements> requirements = std::nullopt);
    static std::shared_ptr<WorldScene> selectLevel(std::string_view id,
                                                  const std::filesystem::path& levelsDirectory);
    const shadow::LevelInfo* levelInfo() const { return levelInfo_; }
    void load() override;
    void update(const float& dt) override;
    void render() override;
    void unload() override;

    shadow::World& world() { return mission_.value().world(); }
    const shadow::Rect& playerBody() const { return player_; }
    PlayerMode playerMode() const { return playerMode_; }
    std::vector<shadow::Rect>& guardBodies() { return guards_; }
    const std::vector<shadow::Rect>& guardBodies() const { return guards_; }
    shadow::MissionStatus missionStatus() const { return mission_.value().status(); }
    shadow::InteractionResult lastInteraction() const { return lastInteraction_; }
    void setMissionPaused(bool paused);
    void restartMission();
    void reportPlayerCaught();
    // Runs after the world and actor bodies have been restored on restart.
    void setEnemyResetCallback(std::function<void()> callback);

private:
    void resetActors();
    void step(float dt);
    void updateWindowTitle(sf::RenderWindow& window);
    std::filesystem::path levelPath_;
    const shadow::LevelInfo* levelInfo_ = nullptr;
    std::optional<shadow::MissionRequirements> requirements_;
    std::optional<shadow::Mission> mission_;
    shadow::Rect player_{};
    PlayerMode playerMode_ = PlayerMode::Walk;
    std::vector<shadow::Rect> guards_;
    std::function<void()> resetEnemies_;
    shadow::InteractionResult lastInteraction_ = shadow::InteractionResult::None;
    std::string windowTitle_;
    float accumulator_ = 0.f;
    bool interactHeld_ = false, resetHeld_ = false, pauseHeld_ = false;
};
