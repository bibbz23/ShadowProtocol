//
//  Draw.hpp
//  
//
//  Created by Michell Jagec on 03/12/2026.
//
#pragma once
#include "shadow/World.hpp"
#include <SFML/Graphics.hpp>

// Drawing helpers used by WorldScene and GuardEntity

// Draw a filled rectangle
void drawRect(sf::RenderWindow& window, shadow::Rect r, sf::Color colour);

// Draw a vision cone that stops at walls
void DrawCone(sf::RenderWindows& window, const shadow::World& world, shadow::Vec2 pos, shadow::Vec2 facing, float range, float halfAngle, sf::Color colour);
