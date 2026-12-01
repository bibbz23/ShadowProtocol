#pragma once

#include "shadow/World.hpp"
#include <cstdint>

namespace shadow {

enum class MovementMode { Walk, Sprint, Crouch };
enum class NoiseSource { Walking, Sprinting, Crouching, Distraction };
enum class ThrowResult { Ignored, Thrown, OnCooldown };

struct EmitterSettings {
    float maxDistance = 220.f;
    float travelSpeed = 360.f;
    float noiseRadius = 140.f;
};

struct NoiseEvent {
    std::uint64_t id;
    Vec2 position;
    float radius;
    NoiseSource source;
    float remainingSeconds;
};

bool canHear(const NoiseEvent& event, Vec2 listener);

class PlayerFeedback {
public:
    static constexpr float cooldownSeconds = 8.f;
    explicit PlayerFeedback(EmitterSettings settings = {});

    ThrowResult throwEmitter(Vec2 origin, Vec2 aim);
    void advanceCooldown(float dt);
    void step(float dt, const World& world, Vec2 previous, Vec2 current, MovementMode mode);
    void reset();

    float cooldownRemaining() const { return static_cast<float>(cooldownRemaining_); }
    const std::optional<Rect>& projectile() const { return projectile_; }
    const std::vector<NoiseEvent>& noiseEvents() const { return noiseEvents_; }

private:
    void emitNoise(Vec2 position, NoiseSource source, float radius, float duration);

    EmitterSettings settings_;
    std::optional<Rect> projectile_;
    Vec2 target_{};
    double cooldownRemaining_ = 0.0;
    float strideDistance_ = 0.f;
    std::uint64_t nextNoiseId_ = 1;
    std::vector<NoiseEvent> noiseEvents_;
};

} // namespace shadow
