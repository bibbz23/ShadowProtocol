#include "shadow/Security.hpp"
#include <algorithm>
#include <cmath>

namespace shadow {

void Security::reset(const World& world) {
    timer = 0.f;
    cameraList.clear();
    for (int i = 0; i < (int)world.cameras().size(); i++) {
        CameraAI camera;
        camera.facing = world.cameras()[i].facing;
        cameraList.push_back(camera);
    }
}

bool Security::updateCameras(float dt, const World& world, Rect player) {
    timer += dt;
    Vec2 playerPos = center(player);
    bool alarm = false;
    
    for (int i = 0; i < (int)cameraList.size(); i++) {
        CameraAI& camera = cameraList[i];
        const CameraPlacement& placement = world.cameras()[i];
        
        // Sweep left and right around the starting direction
        float baseAngle = std::atan2(placement.facing.y, placement.facing.x);
        float angle = baseAngle + CAMERA_SWEEP * std::sin(timer * CAMERA_SWEEP_SPEED);
        camera.facing = Vec2{std::cos(angle), std::sin(angle)};
        
        // Fill awareness bar while the player is in view, drain it otherwise
        bool seesPlayer = visible(world, placement.position, camera.facing, playerPos, CAMERA_VIEW_RANGE, CAMERA_VIEW_ANGLE);
        if (seesPlayer) camera.awareness += CAMERA_AWARENESS_UP * dt;
        else camera.awareness -= CAMERA_AWARENESS_DOWN * dt;
        camera.awareness = std::clamp(camera.awareness, 0.1f, 1.f);
        
        if (seesPlayer && camera.awareness >= 1.f) alarm = true;
    }
    return alarm;
}

float Security::cameraAlert() const {
    float highest = 0.f;
    for (int i = 0; i < (int)cameraList.size(); i ++) {
        if (cameraList[i].awareness > highest) highest = cameraList[i].awareness;
    }
    return highest;
}

} // namespace shadow
