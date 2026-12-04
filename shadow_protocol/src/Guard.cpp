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

// turn the current direction towards the wanted one by at most maxTurn radians (this is for smooth turning)
static Vec2 turnTowards(Vec2 current, Vec2 wanted, float maxTurn) {
    const float PI = 3.14159265f;
    float currentAngle = std::atan2(current.y, current.x);
    float wantedAngle = std::atan2(wanted.y, wanted.x);
    
    // Difference between the angles, keep between -PI and PI to ensure turning the short way
    float diff = wantedAngle - currentAngle;
    while (diff > PI) diff -= 2 * PI;
    while (diff < -PI) diff += 2 * PI;
    
    // Don't turn more than maxTurn this step
    if (diff > maxTurn) diff = maxTurn;
    if (diff < -maxTurn) diff = -maxTurn;
    
    float newAngle = currentAngle + diff;
    return Vec2{std::cos(newAngle), std::sin(newAngle)};
}


// Check if someone can at origin - looking along facing - see target?
bool visible(const World& world, Vec2 origin, Vec2 facing, Vec2 target, float range, float halfAngle) {
    float d = distance(origin, target);
    if (d > range) return false;
    
    // Very close will count as seen even if the angle check fails
    if (d >= 1.f) {
        Vec2 dir = direction(origin, target);
        float dot = dir.x * facing.x + dir.y * facing.y;
        if (dot < std::cos(halfAngle)) return false; // outside the cone
    }
    return world.clearSight(origin, target); // walls block sight
}

// Breadth search over the tile grid. return a list of points to walk through.
std::vector<Vec2> findRoute(const World& world, Rect body, Vec2 target) {
    float tile = world.tileSize();
    int cols = (int)(world.width() / tile); // columns
    int rows = (int)(world.height() / tile); // rows
    
    // If we can walk straight there, don't bother searching
    Vec2 reached = world.clipTravel(body, target);
    if (distance(reached, target) < 0.02f && !world.blocked(centeredBody(target, body.w, body.h))) {
        return {target};
    }
    
    // work out which tiles the guard and player target is located
    Vec2 start = center(body);
    int startX = std::clamp((int)(start.x / tile), 0, cols - 1);
    int startY = std::clamp((int)(start.y / tile), 0, rows - 1);
    int goalX = std::clamp((int)(target.x / tile), 0, cols - 1);
    int goalY = std::clamp((int)(target.y / tile), 0, rows - 1);
    
    int startIndex = startY * cols + startX;
    int goalIndex = goalY * cols + goalX;
    
    // parent[i] = the tile we came from to reach tile i (-1 - not visited yet)
    std::vector<int> parent(cols * rows, -1);
    std::vector<int> queue;
    queue.push_back(startIndex);
    parent[startIndex] = startIndex;
    
    int best = startIndex; // closest tile to the target found so far
    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, 1, -1};
    
    for (int q = 0; q < (int)queue.size(); q++) {
        int current = queue[q];
        int x = current % cols;
        int y = current / cols;
        Vec2 currentCentre{(x + 0.5f) * tile, (y + 0.5f) * tile};
        
        int bestX = best % cols;
        int bestY = best / cols;
        Vec2 bestCentre{(bestX + 0.5f) * tile, (bestY + 0.5f) * tile};
        if (distance(currentCentre, target) < distance(bestCentre, target)) best = current;
        
        if (current == goalIndex) {
            best = current;
            break;
        }
        
        // check the four neighbours
        for (int n = 0; n < 4; n++) {
            int nx = x + dx[n];
            int ny = y + dy[n];
            if (nx < 0 || nx >= cols || ny < 0 || ny >= rows) continue;
            
            int next = ny * cols + nx;
            if (parent[next] != -1) continue; // already visited tile
            
            Vec2 nextCentre{(nx + 0.5f) * tile, (ny + 0.5f) * tile};
            if (world.blocked(centeredBody(nextCentre, body.w, body.h))) continue;
            
            parent[next] = current;
            queue.push_back(next);
        }
    }
    
    // Walk back from the best tile to start - build path
    std::vector<Vec2> result;
    int i = best;
    while (i != startIndex) {
        result.push_back(Vec2{(i % cols + 0.5f) * tile, (i / cols + 0.5f) * tile});
        i = parent[i];
    }
    
    std::reverse(result.begin(), result.end());
    
    // line up with the centre of the current tile first, but only if we can't
    // walk straight to the next tile. Otherwise the guard keeps stepping back to
    // its tile centre every time the path is recalculated (snappy movement)
    Vec2 startCentre{(startX + 0.5f) * tile, (startY + 0.5f) * tile};
    bool canGoStraight = !result.empty() && distance(world.clipTravel(body, result[0]), result[0]) < 0.02f;
    if (!canGoStraight) result.insert(result.begin(), startCentre);
    
    // finish on exact target point - if reached its tile
    if (best == goalIndex && !world.blocked(centeredBody(target, body.w, body.h))) {
        result.push_back(target);
    }
    return result;
}

Guard::Guard(Vec2 spawnPoint, Patrol patrolRoute, int guardId) {
    id =  guardId;
    spawn = spawnPoint;
    patrol = patrolRoute;
    reset();
}

void Guard::reset() {
    body = centeredBody(spawn, GUARD_SIZE, GUARD_SIZE);
    state = GuardState::Patrol;
    facing = patrol.facing;
    if (facing.x == 0.f && facing.y == 0.f) facing = Vec2{1,0};
    wantedFacing = facing;
    target = spawn;
    waypoint = 0;
    awareness = 0.f;
    searchTimer = 0.f;
    replanTimer = 0.f;
    blockedTimer = 0.f;
    path.clear();
}

void Guard::setTarget(GuardState newState, Vec2 point) {
    // Make a new path straight away if the state changed its target or the target moved a lot
    if (state != newState || distance(target, point) > 20.f) replanTimer = 0.f;
    state = newState;
    target = point;
    if (newState == GuardState::Investigate) searchTimer = 6.f;
}

// true if testBody overlaps any guard except this one
bool Guard::touchesOtherGuard(Rect testBody, const SecurityContext& context) const {
    for (int i = 0; i < (int)context.guardBodies.size(); i++) {
        if (i == id) continue; // skip ourselves
        if (overlaps(testBody, context.guardBodies[i])) return true;
    }
    return false;
}


void Guard::hear(const NoiseEvent& event) {
    if (state == GuardState::Chase) return; // guard is already chasing, ignore noises
    if (canHear(event, center(body))) {
        setTarget (GuardState::Investigate, event.position);
    }
}

bool Guard::update(float dt, const SecurityContext& context) {
    const World& world = *context.world;
    Vec2 playerPos = center(context.player);
    Vec2 pos = center(body);
    
    // Vision and awareness
    bool seesPlayer = visible(world, pos, facing, playerPos, GUARD_VIEW_RANGE, GUARD_VIEW_ANGLE);
    if (seesPlayer) awareness += GUARD_AWARENESS_UP * dt;
    else awareness -= GUARD_AWARENESS_DOWN * dt;
    awareness = std::clamp(awareness, 0.f, 1.f);
    
    if(overlaps(body, context.player)) return true; // player has been caught
    
    // Decide which state to be in
    bool fullySeen = seesPlayer && (awareness >= 1.f || state == GuardState::Chase);
    if (context.alarm || fullySeen) {
        setTarget(GuardState::Chase, playerPos);
    } else if (state == GuardState::Chase && !seesPlayer) {
        state = GuardState::Search; // player has been lost
        searchTimer = 3.f;
    }
    
    if (state == GuardState::Patrol && !patrol.waypoints.empty()) {
        // move on to the next waypoint once we have reached the current one
        if (distance(pos, patrol.waypoints[waypoint]) < 3.f) {
            waypoint = (waypoint + 1) % (int)patrol.waypoints.size();
            replanTimer = 0.f;
        }
        setTarget(GuardState::Patrol, patrol.waypoints[waypoint]);
    } else if (state == GuardState::Investigate) {
        searchTimer -= dt;
        if (distance(pos, target) < 4.f || searchTimer <= 0.f) {
            state = GuardState::Search;
            searchTimer = 2.f;
        }
    }
    
    if (state == GuardState::Search) {
        searchTimer -= dt;
        if (searchTimer <= 0.f) {
            state = GuardState::Patrol; // Give up and go back to patrolling
            replanTimer = 0.f;
        }
    }
    
    // Update the path ever so often
    replanTimer -= dt;
    if (replanTimer <= 0.f) {
        path = findRoute(world, body, target);
        replanTimer = GUARD_REPLAN_TIME;
    }
    
    // Remove the point we have already reached
    while (!path.empty() && distance(pos, path[0]) < 2.f) {
        path.erase(path.begin());
    }
    
    // Move towards the next point
    if (!path.empty()) {
        Vec2 dir = direction(pos, path[0]);
        float speed = GUARD_PATROL_SPEED;
        if (state == GuardState::Chase) speed = GUARD_CHASE_SPEED;
        
        // slow donw while still turning, so the guard turns the corner istead of sliding
        float lookingTheRightWay = facing.x * dir.x + facing.y * dir.y; // 1 = facing dir, 0 = side-on, -1 = backwards
        if (lookingTheRightWay < 0.2f) lookingTheRightWay = 0.2f; // never fully stops
        speed *= lookingTheRightWay;
        
        float step = std::min(speed * dt, distance(pos, path[0]));
        Rect newBody = world.move(body, Vec2{dir.x * step, dir.y * step});
        
        // would this move walk into another guard? (moves that start already
        // overlappings are allowed, so two guards are always separate.)
        bool blockedByGuard = touchesOtherGuard(newBody, context) && !touchesOtherGuard(body, context);
        
        if (blockedByGuard && blockedTimer < GUARD_GIVE_WAY_TIME) {
            blockedTimer += dt; // wait for the other guard to move
            wantedFacing = dir; // keep looking where we want to go
        } else {
            // free to move (or waited long enough)
            blockedTimer = 0.f;
            // turn to face the way we moved if we actualyl moved
            if (distance(center(newBody), pos) > 0.001f) wantedFacing = dir;
            body = newBody;
        }
    }
    
    // Turn smoothly towards the way we want to face
    float turnSpeed = GUARD_TURN_SPEED;
    if (state == GuardState::Chase) turnSpeed = GUARD_CHASE_TURN_SPEED;
    facing = turnTowards(facing, wantedFacing, turnSpeed * dt);
    
    return overlaps(body, context.player);
}
} // namespace shadow
