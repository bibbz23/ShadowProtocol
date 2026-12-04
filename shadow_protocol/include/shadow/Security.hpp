#pragma once
#include "shadow/Guard.hpp"

namespace shadow {
// Camera Settings
const float CAMERA_VIEW_RANGE = 190.f;
const float CAMERA_VIEW_ANGLE = 0.52f; // half the coen in radians
const float CAMERA_SWEEP = 0.75f; // how far the camera turns each way in radians
const float CAMERA_SWEEP_SPEED = 0.9f;
const float CAMERA_AWARENESS_UP = 0.9f;
const float CAMERA_AWARENESS_DOWN = 0.65f;

struct CameraAI { Vec2 facing{1,0}; float awareness = 0.f; };

// looks after cameras, guards are now handled separately (Guard.hpp)
class Security {
public:
    void reset(const World& world);
    
    // Returns true if any cameras has fully spotted the player
    bool updateCameras(float dt, const World& world, Rect player);
    
    const std::vector<CameraAI>& cameras() const {return cameraList; }
    
    // highest awareness of all cameras (0 to 1), used for HUD alert bar
    float cameraAlert() const;
    
private:
    std::vector<CameraAI> cameraList;
    float timer = 0.f;
    
};
} // namespace shadow
