//
//  Draw.cpp
//  
//
//  Created by Michell Jagec on 03/12/2026.
//
#include "Draw.hpp"
#include <cmath>

void drawRect(sf::RenderWindow& window, shadow::Rect r, sf::Color colour) {
    sf::RectangleShape shape(sf::Vector2f(r.w, r.h));
    shape.setPosition(r.x, r.y);
    shape.setFillColor(colour);
    window.draw(shape);
}

void drawCone(sf::RenderWindow& window, const shadow::World& world, shadow::Vec2 pos, shadow::Vec2 facing, float range, float halfAngle, sf::Color colour) {
    const int points = 24; // edge point count for the cone
    
    // triangle fan: first point = guard, rest go around the edge
    sf::VertexArray cone(sf::TriangleFan, points + 1);
    cone[0] = sf::Vertex(sf::Vector2f(pos.x, pos.y), colour);
    
    float facingAngle = std::atan2(facing.y, facing.x);
    float startAngle = facingAngle - halfAngle;
    float angleStep = (2.f * halfAngle) / (points - 1);
    
    for (int i = 0; i < points; i++) {
        float angle = startAngle + angleStep * i;
        
        // Where the edge would be without walls
        shadow::Vec2 edge{pos.x + range * std::cos(angle), pos.y + range * std::sin(angle)};
        
        // stop the line early if it hits a wall
        shadow::Vec2 end = world.clipTravel(shadow::centeredBody(pos, 0.1f, 0.1f), edge);
        
        cone[i +1] = sf::Vertex(sf::Vector2f(end.x, end.y), colour);
    }
    window.draw(cone);
}
