//
//  GuardEntity.cpp
//  
//
//  Created by Michell Jagec on 03/12/2026.
//
#include "GuardEntity.hpp"
#include "Draw.hpp"
#include "renderer.hpp"
#include <cmath>

GuardComponent::GuardComponent(Entity* parent, shadow::Guard guard, const shadow::SecurityContext* ctx, const shadow::World* w)
: Component(parent), guardLogic(guard), context(ctx), world(w) {}

void GuardComponent::update(const float& dt) {
    caught = guardLogic.update(dt, *context);
    
    // keep the entity's position and rotation in sync with the guard
    shadow::Vec2 c = shadow::center(guardLogic.getBody());
    _parent->set_position(sf::Vector2f(c.x, c.y));
    shadow::Vec2 f = guardLogic.getFacing();
    _parent->set_rotation(std::atan2(f.y, f.x) * 180.f / 3.14159f);
}

// Mix two colours: t = 0 gives a, t = 1 gives b
static sf::Color mixColour(sf::Color a, sf::Color b, float t) {
    return sf::Color((sf::Uint8)(a.r + (b.r - a.r) * t),
                     (sf::Uint8)(a.g + (b.g - a.g) * t),
                     (sf::Uint8)(a.b + (b.b - a.b) * t),
                     (sf::Uint8)(a.a + (b.a - a.a) * t));
}

// draws a "!" shape centered on x, with its top at y
static void drawExclamation(sf::RenderWindow& window, float x, float y, sf::Color colour) {
    drawRect(window, shadow::Rect{x - 1.5f, y, 3.f, 7.f}, colour); // Line
    drawRect(window, shadow::Rect{x - 1.5f, y + 9.f, 3.f, 3.f}, colour); // dot
}


void GuardComponent::render() {
    sf::RenderWindow& window = Renderer::get_window();
    shadow::Rect body = guardLogic.getBody();
    shadow::GuardState state = guardLogic.getState();
    float awareness = guardLogic.getAwareness();
    
    const sf::Color calmCone(255, 160, 70, 45);
    const sf::Color alertCone(255, 50, 50, 90);
    const sf::Color yellow(250, 210, 60);
    const sf::Color red(255, 70, 50);
    
    // Vision cone: goes from orange to red as awareness fills
    sf::Color coneColour = mixColour(calmCone, alertCone, awareness);
    if (state == shadow::GuardState::Chase) coneColour = alertCone;
    drawCone(window, *world, shadow::center(body), guardLogic.getFacing(), shadow::GUARD_VIEW_RANGE, shadow::GUARD_VIEW_ANGLE, coneColour);
    
    // Body: brighter red while chasing
    sf::Color bodyColour(185, 55, 65);
    if (state == shadow::GuardState::Chase) bodyColour = sf::Color(255, 90, 50);
    drawRect(window, body, bodyColour);
    
    // Awareness bar above the head (only shown when the guard notices something)
    float barY = body.y - 6.f;
    if (awareness > 0.f || state != shadow::GuardState::Patrol) {
        drawRect(window, shadow::Rect{body.x, barY, body.w, 3.f}, sf::Color(40, 40, 50));
        sf::Color barColour = yellow;
        if (awareness >= 1.f || state == shadow::GuardState::Chase) barColour = red;
        drawRect(window, shadow::Rect{body.x, barY, body.w * awareness, 3.f}, barColour);
    }
    
    // State icon: yellow "!" = suspicious / investigating / searching, red "!" = chasing
    float iconX = body.x + body.w / 2.f;
    float iconY = barY - 14.f;
    if (state == shadow::GuardState::Chase) {
        drawExclamation(window, iconX, iconY, red);
    } else if (state == shadow::GuardState::Investigate || state == shadow::GuardState::Search || awareness > 0.f) {
        drawExclamation(window, iconX, iconY, yellow);
    }
    
}

std::shared_ptr<GuardComponent> makeGuardEntity(EntityManager& entities, shadow::Vec2 spawn,
                                                const shadow::Patrol& patrol,
                                                int id,
                                                const shadow::SecurityContext* context,
                                                const shadow::World* world) {
    auto entity = std::make_shared<Entity>();
    auto component = entity->add_component<GuardComponent>(shadow::Guard(spawn, patrol, id), context, world);
    entities.list.push_back(entity);
    return component;
}
