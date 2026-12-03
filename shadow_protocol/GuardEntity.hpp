//
//  GuardEntity.hpp
//  
//
//  Created by Michell Jagec on 03/12/2026.
//
#pragma once
#include "ecm.hpp"
#include "shadow/Guard.hpp"
#include <memory>

// Engine component for the guard, this hold the guard logic (shadow::Guard))
// Updates it each step and draws it
class GuardComponent : public Component {
public:
    GuardComponent(Entity* parent, shadow::Guard guard, const shadow::SecurityContext* context, const shadow::World* world);
    
    void update(const float& dt) override;
    void render() override;
    
    shadow::Guard& guard() {return guardLogic; }
    bool caughtPlayer() const { return caught; }
    
private:
    shadow::Guard guardLogic;
    const shadow::SecurityContext* context;
    const shadow::World* world;
    bool caught = false;
};

// Create guard entity, add to the list and return the component.
std::shared_ptr<GuardComponent> makeGuardEntity(EntityManager& entities, shadow::Vec2 spawn, const shadow::Patrol& patrol, int id, const shadow::SecurityContext* context, const shadow::World* world);



