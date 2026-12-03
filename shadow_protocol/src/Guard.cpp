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
    float d = distance(origin, target);
    if (d > range) return false;
    
    // Very close will count as seen even if the angle check fails
    if (d >= 1.f) {
        Vec2 dir = direction(origin, target);
        float dot = dir.x * facing.x + dir.y * facing.y;
        if (dot < std::cos(halfAngle)) return false; // outside the cone
    }
    return world.clearSight(origin, target;) // walls block sight
}

// Breadth search over the tile grid. return a list of points to walk through.
std::vector<Vec2> findRoute(const World& world, Rect body, Vec2 target) {
    float tile = world.tileSize();
    int cols = (int)(world.width() / tile); // columns
    int rows = (int)(world.height() / tile) // rows
    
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
        
        int bestX = best % cols:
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
            if (world.blocked(centeredBody(nextCentrem body.w, body.h))) continue;
            
            parent[next] = current;
            queue.push_back(next);
        }
    }
    
    
    
    
}

}
