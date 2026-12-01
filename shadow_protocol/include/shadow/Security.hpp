#pragma once
#include "shadow/PlayerFeedback.hpp"
namespace shadow {
enum class GuardState { Patrol, Investigate, Chase, Search };
struct GuardAI {
    GuardState state = GuardState::Patrol;
    Vec2 facing{1,0}, target{};
    std::size_t waypoint = 0;
    float awareness = 0, searchTime = 0, replan = 0;
    std::vector<Vec2> path;
};
struct CameraAI { Vec2 facing{1,0}; float awareness = 0; };
class Security {
public:
    void reset(const World& world);
    void hear(const NoiseEvent& event, const std::vector<Rect>& bodies);
    bool update(float dt, const World& world, Rect player, std::vector<Rect>& bodies);
    const std::vector<GuardAI>& guards() const { return guards_; }
    const std::vector<CameraAI>& cameras() const { return cameras_; }
    float alert() const;
private:
    std::vector<GuardAI> guards_;
    std::vector<CameraAI> cameras_;
    float elapsed_ = 0;
};
bool visible(const World& world, Vec2 origin, Vec2 facing, Vec2 target, float range, float halfAngle);
} // namespace shadow
