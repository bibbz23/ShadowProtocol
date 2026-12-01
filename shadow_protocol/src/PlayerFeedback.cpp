#include "shadow/PlayerFeedback.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace shadow {
namespace {
constexpr float emitterSize = 8.f;
constexpr float strideLength = 36.f;
}

bool canHear(const NoiseEvent& event, Vec2 listener) {
    return event.remainingSeconds > 0.f &&
           std::hypot(listener.x - event.position.x, listener.y - event.position.y) <= event.radius;
}

PlayerFeedback::PlayerFeedback(EmitterSettings settings) : settings_(settings) {
    if (!std::isfinite(settings.maxDistance) || settings.maxDistance <= 0.f ||
        !std::isfinite(settings.travelSpeed) || settings.travelSpeed <= 0.f ||
        !std::isfinite(settings.noiseRadius) || settings.noiseRadius <= 0.f)
        throw std::invalid_argument("Emitter settings must be finite positive values");
}

ThrowResult PlayerFeedback::throwEmitter(Vec2 origin, Vec2 aim) {
    if (cooldownRemaining_ > 0.f || projectile_) return ThrowResult::OnCooldown;
    const float dx = aim.x - origin.x, dy = aim.y - origin.y;
    const float distance = std::hypot(dx, dy);
    if (!std::isfinite(distance) || distance < 1.f) return ThrowResult::Ignored;

    const float scale = std::min(1.f, settings_.maxDistance / distance);
    target_ = {origin.x + dx * scale, origin.y + dy * scale};
    projectile_ = centeredBody(origin, emitterSize, emitterSize);
    cooldownRemaining_ = cooldownSeconds;
    return ThrowResult::Thrown;
}

void PlayerFeedback::advanceCooldown(float dt) {
    cooldownRemaining_ = std::max(0.0, cooldownRemaining_ - dt);
}

void PlayerFeedback::step(float dt, const World& world, Vec2 previous, Vec2 current, MovementMode mode) {
    for (auto& event : noiseEvents_) event.remainingSeconds -= dt;
    noiseEvents_.erase(std::remove_if(noiseEvents_.begin(), noiseEvents_.end(),
        [](const NoiseEvent& event) { return event.remainingSeconds <= 0.f; }), noiseEvents_.end());

    if (projectile_) {
        const auto from = center(*projectile_);
        const float dx = target_.x - from.x, dy = target_.y - from.y;
        const float distance = std::hypot(dx, dy);
        const float travel = settings_.travelSpeed * dt;
        const bool reachedTarget = distance <= travel;
        const float scale = reachedTarget ? 1.f : travel / distance;
        const Vec2 next{from.x + dx * scale, from.y + dy * scale};
        const auto position = world.clipTravel(*projectile_, next);
        if (reachedTarget || std::hypot(next.x - position.x, next.y - position.y) > 0.001f) {
            projectile_.reset();
            emitNoise(position, NoiseSource::Distraction, settings_.noiseRadius, 1.1f);
        } else {
            projectile_ = centeredBody(position, emitterSize, emitterSize);
        }
    }

    strideDistance_ += std::hypot(current.x - previous.x, current.y - previous.y);
    if (strideDistance_ >= strideLength) {
        strideDistance_ = std::fmod(strideDistance_, strideLength);
        switch (mode) {
        case MovementMode::Walk: emitNoise(current, NoiseSource::Walking, 56.f, 0.22f); break;
        case MovementMode::Sprint: emitNoise(current, NoiseSource::Sprinting, 112.f, 0.28f); break;
        case MovementMode::Crouch: emitNoise(current, NoiseSource::Crouching, 20.f, 0.16f); break;
        }
    }
}

void PlayerFeedback::emitNoise(Vec2 position, NoiseSource source, float radius, float duration) {
    noiseEvents_.push_back({nextNoiseId_++, position, radius, source, duration});
}

void PlayerFeedback::reset() {
    projectile_.reset();
    noiseEvents_.clear();
    cooldownRemaining_ = 0.0;
    strideDistance_ = 0.f;
}

} // namespace shadow
