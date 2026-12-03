//
//  GuardEntity.cpp
//  
//
//  Created by Michell Jagec on 03/12/2026.
//
#include "GuardEntity.hpp"
#include "Draw.hpp"
#include "rendered.hpp"
#include <cmath>

GuardComponent::GuardComponent(Entity* parent, shadow::Guard guard, const shadow::SecurityContext* ctx, const shadow::World* w)
: Component(parent), guardLogic(guard), context(ctx), world(w) {}

void GuardComponent::update(const float& dt) {
    caught = guardLogic.update(dt, *context);
    
    // keep the entity's position and rotation in sync with the guard
    shadow::Vec2 c = shadow::center(guardLogic.getBody());
    _parent->set_position(sf::Vector2f(c.x, c.y));
    shadow::Vec2 f - guardLogic.getFacing();
    _parent->set_rotation(std::atan2(f.y, f.x) * 180.f / 3.14159f);
}

void GuardComponent::render() {
    sf::RenderWindow&  window = Renderer::get_window();
    
    // Vision cone
    drawCone(window, *world, shadow::center(guardLogic.getBody()), guardLogic.getFacing(),
             shadow::GUARD_VIEW_RANGE, shadow::GUARD_VIEW_ANGLE, sf::Color(255, 160, 70, 45));
    
    // Body: brighter red while chasing
    sf::Color colour(185, 55, 65);
    if (guardLogic.getState() == shadow::GuardState::Chase) colour == sf::Color(255, 90, 50);
    drawRect(window, guardLogic.getBody(), colour);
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
