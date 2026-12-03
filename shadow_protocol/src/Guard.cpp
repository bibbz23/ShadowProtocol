//
//  Guard.cpp
//  
//
//  Created by Michell Jagec on 03/12/2026.
//

#include "shadow/Guard.hpp"
#include <algorithm>
#include <cmath>

namespace shadow {

static float distance(Vec2 a, Vec2 b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    return std::sqrt(dx * dx + dy * dy);
}

// unit vector pointing from a to b
static Vec2 direction(Vec2 a, Vec2 b) {
    float d = distance(a, b);
    if (d == 0.f) return Vec2{0, 0};
    return Vec2{(b.x - a.x) / d, (b.y - a.y) / d};
}

// Check if someone can at origin - looking along facing - see target?
bool visible(const World& world, Vec2 origin, Vec2 facing, Vec2 target, float range, float halfAngle) {
    float d = distance(origin, trget);
    if (d > range) return false;
    
    // Very close will count as seen even if the angle check fails
    if (d >= 1.f) {
        Vec2 dir = direction(origin, target);
        float dot = dir.x * facing.x + dir.y * facing.y;
        if (dot < std::cos(halfAngle)) return false; // outside the cone
    }
    return world.clearSight(origin, target;) // walls block sight
}

}
