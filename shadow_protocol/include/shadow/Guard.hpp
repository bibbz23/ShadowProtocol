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
const float GUARD_VIEW_RANGE = 155.f; // radians, half of the cone
const float GUARD_AWARENESS_UP = 1.6f; // guard awareness meter - while player is seen
const float GUARD_AWARENESS_DOWN = 0.65f; // how fast awareness drains - while player is not seen
const float GUARD_REPLAN_TIME = 0.5f; // seconds between path updates

enum class GuardState {Patrol, Investigate, Chase, Search};

// information needed for every guard - each step.
// WorldScene fills this in before updating the guard entity.
struct SecurityContext{
    const World* world = nullptr;
    Rect player{};
    bool alarm = false; // true when a camera has fully seen the playerr
};

// GUARD CLASS init
// One Guard. no SFML code - can be tested without a window
class Guard {
public:
    Guard(Vec2 spawn, Patrol patrol);
    void reset();
    void hear( const NoiseEvent& event); // noise event from player
    bool update(float dt, const SecurityContext& context); // this will return true if player is caught
    
    Rect getBody() const {return body; }
    void setBody(Rect newBody) {body = newBody; }
    GuardState getState() const {return state; }
    Vec2 getFacing() const { return facing; }
    float getAwareness() const { return awareness; }
}


}
