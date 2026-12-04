#pragma once
#include "game_system.hpp"
#include "shadow/Levels.hpp"
#include "shadow/PlayerFeedback.hpp"
#include "shadow/Security.hpp"
#include "shadow/Score.hpp"
#include "Audio.hpp"
#include "Controls.hpp"
#include "GuardEntity.hpp"
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// The game scene uses the practical engine's update and rendering loop.
class WorldScene : public Scene {
public:
    using PlayerMode = shadow::MovementMode;
    enum class FeedbackEvent { DistractionThrown, DistractionLanded, ThrowOnCooldown, NoiseGenerated, KeycardCollected,
                               DriveCollected, KeycardRequired, DoorOccupied };
    using FeedbackCallback = std::function<void(FeedbackEvent, const shadow::NoiseEvent*)>;

    explicit WorldScene(std::filesystem::path levelPath,
                        std::optional<shadow::MissionRequirements> requirements = std::nullopt,
                        shadow::EmitterSettings emitterSettings = {});
    static std::shared_ptr<WorldScene> selectLevel(std::string_view id,
                                                  const std::filesystem::path& levelsDirectory);
    const shadow::LevelInfo* levelInfo() const { return levelInfo_; }
    void load() override;
    void update(const float& dt) override;
    void render() override;
    void unload() override;
    void configurePresentation(std::shared_ptr<Controls> controls, const std::filesystem::path& fontPath, std::function<void()> returnToMenu);
    float alertLevel() const;
    // Only meaningful once the mission is completed.
    const shadow::ScoreBreakdown& score() const { return score_; }
    void handleEvent(const sf::Event& event) override;

    shadow::World& world() { return mission_.value().world(); }
    const shadow::Rect& playerBody() const { return player_; }
    PlayerMode playerMode() const { return playerMode_; }
    std::vector<shadow::Rect> guardBodies() const;
    const std::vector<std::shared_ptr<GuardComponent>>& guards() const {return guards_; }
    shadow::MissionStatus missionStatus() const { return mission_.value().status(); }
    shadow::InteractionResult lastInteraction() const { return lastInteraction_; }
    shadow::ThrowResult throwDistraction(shadow::Vec2 aim);
    const shadow::PlayerFeedback& playerFeedback() const { return feedback_; }
    // Callbacks observe events during the update. Copy event data that needs to outlive the call.
    void setNoiseCallback(std::function<void(const shadow::NoiseEvent&)> callback);
    void setFeedbackCallback(FeedbackCallback callback);
    // Shared with the menu so the sounds are only loaded once.
    void setAudio(std::shared_ptr<shadow::GameAudio> audio);
    void setMissionPaused(bool paused);
    void restartMission();
    void reportPlayerCaught();
    // Runs after the world and actor bodies have been restored on restart.
    void setEnemyResetCallback(std::function<void()> callback);

private:
    void resetActors();
    void step(float dt);
    void interact();
    void publishNoise();
    void updateWindowTitle(sf::RenderWindow& window);
    void drawHud(sf::RenderWindow& window);
    // Scores the run and keeps the best one per mission.
    void recordScore();
    shadow::ScoreBreakdown score_;
    float peakAlert_ = 0.f;
    bool scored_ = false;
    shadow::Security security_;
    std::shared_ptr<shadow::GameAudio> audio_;
    std::shared_ptr<Controls> controls_ = std::make_shared<Controls>();
    sf::Font font_;
    bool fontLoaded_ = false;
    std::function<void()> returnToMenu_;
    shadow::Vec2 aimDirection_{1,0};
    std::filesystem::path levelPath_;
    const shadow::LevelInfo* levelInfo_ = nullptr;
    std::optional<shadow::MissionRequirements> requirements_;
    std::optional<shadow::Mission> mission_;
    shadow::Rect player_{};
    PlayerMode playerMode_ = PlayerMode::Walk;
    EntityManager guardEntities_;
    std::vector<std::shared_ptr<GuardComponent>> guards_;
    shadow::SecurityContext securityContext_;
    std::function<void()> resetEnemies_;
    shadow::PlayerFeedback feedback_;
    std::function<void(const shadow::NoiseEvent&)> noiseCallback_;
    FeedbackCallback feedbackCallback_;
    std::uint64_t lastNoiseId_ = 0;
    float interactionTime_ = 0.f;
    bool cooldownDenied_ = false;
    shadow::InteractionResult lastInteraction_ = shadow::InteractionResult::None;
    std::string windowTitle_;
    float accumulator_ = 0.f;
    bool interactHeld_ = false, resetHeld_ = false, pauseHeld_ = false, throwHeld_ = false;
};
