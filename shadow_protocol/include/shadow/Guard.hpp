//
//  Guard.hpp
//  
//
//  Created by Michell Jagec on 03/12/2026.
//
#pragma once
#include "shadow/PlayerFeedback.hpp"
#include <vector>

namespace shadow {

// GUARD SETTINGS - security.hpp values
const float GUARD_SIZE = 20.f;
const float GUARD_PATROL_SPEED = 65.f;
const float GUARD_CHASE_SPEED = 125.f;
const float GUARD_VIEW_RANGE = 155.f;
const float GUARD_VIEW_ANGLE = 0.65f; // radians, half of the cone
const float GUARD_AWARENESS_UP = 1.6f; // guard awareness meter - while player is seen
const float GUARD_AWARENESS_DOWN = 0.65f; // how fast awareness drains - while player is not seen
const float GUARD_REPLAN_TIME = 0.5f; // seconds between path updates
const float GUARD_GIVE_WAY_TIME = 1.0f; // seconds guard waits for another guard
const float GUARD_TURN_SPEED = 2.5f; // radians per second while patrolling
const float GUARD_CHASE_TURN_SPEED = 10.f; // radians per second while chasing

enum class GuardState {Patrol, Investigate, Chase, Search};

// information needed for every guard - each step.
// WorldScene fills this in before updating the guard entity.
struct SecurityContext{
    const World* world = nullptr;
    Rect player{};
    bool alarm = false; // true when a camera has fully seen the playerr
    std::vector<Rect> guardBodies;
};

// GUARD CLASS init
// One Guard. no SFML code - can be tested without a window
class Guard {
public:
    Guard(Vec2 spawn, Patrol patrol, int id = 0);
    void reset();
    void hear( const NoiseEvent& event); // noise event from player
    bool update(float dt, const SecurityContext& context); // this will return true if player is caught
    
    Rect getBody() const {return body; }
    void setBody(Rect newBody) {body = newBody; }
    GuardState getState() const {return state; }
    Vec2 getFacing() const { return facing; }
    float getAwareness() const { return awareness; }
    
private:
void setTarget(GuardState newState, Vec2 point);
    bool touchesOtherGuard(Rect testBody, const SecurityContext& context) const;
    int id; // this guard's position in SecurityContext::guardBodies
Vec2 spawn;
Patrol patrol;

Rect body{};
GuardState state = GuardState::Patrol;
Vec2 facing{1, 0};
Vec2 wantedFacing{1, 0}; // direction the guard is turning towards
Vec2 target{};
int waypoint = 0;
float awareness = 0.f;
float searchTimer = 0.f;
float replanTimer = 0.f;
float blockedTimer = 0.f; // how long the guard has been waiting  for another guard
std::vector<Vec2> path;
};

bool visible(const World& world, Vec2 origin, Vec2 facing, Vec2 target, float range, float halfAngle);
std::vector<Vec2> findRoute(const World& world, Rect body, Vec2 target);

} // namespace shadow
