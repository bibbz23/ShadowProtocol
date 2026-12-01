#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <vector>

namespace shadow {
struct Vec2 { float x{}, y{}; };
// Coordinates are top-left; dimensions must be positive.
struct Rect { float x{}, y{}, w{}, h{}; };
enum class Kind { Wall, Crate, Door, Cabinet };
struct Obstacle {
    Rect bounds;
    Kind kind;
    bool open = false;
    bool locked = false;
};
enum class PickupKind { Keycard, Drive };
struct Pickup { Rect bounds; PickupKind kind; };
struct Patrol { Vec2 facing; std::vector<Vec2> waypoints; };
struct CameraPlacement { Vec2 position; Vec2 facing; };

bool overlaps(Rect a, Rect b);

class World {
public:
    // One tile per character; positions are in world pixels.
    static World load(const std::filesystem::path& file, float tileSize = 32.f);
    float width() const { return width_; }
    float height() const { return height_; }
    float tileSize() const { return tileSize_; }
    Vec2 playerSpawn() const { return playerSpawn_; }
    const std::vector<Vec2>& guardSpawns() const { return guardSpawns_; }
    // When supplied, patrols match guardSpawns() in map reading order.
    const std::vector<Patrol>& patrols() const { return patrols_; }
    const std::vector<CameraPlacement>& cameras() const { return cameras_; }
    const std::vector<Obstacle>& obstacles() const { return obstacles_; }
    const std::vector<Pickup>& pickupSpawns() const { return pickupSpawns_; }
    const std::optional<Rect>& extractionZone() const { return extractionZone_; }

    // True for world bounds and solid objects. Touching edges is allowed.
    bool blocked(Rect body) const;
    // Move by a displacement in pixels, clipping on X then Y (wall sliding).
    // A body must start at a valid, unobstructed location.
    Rect move(Rect body, Vec2 displacement) const;
    // Sweep straight toward the target centre, stopping at the first solid or world edge.
    Vec2 clipTravel(Rect body, Vec2 target) const;
    // Sight from center to center; closed doors, crates and walls block sight.
    bool clearSight(Vec2 from, Vec2 to) const;
    // Finds the nearest reachable door by distance from the point to its bounds.
    std::optional<std::size_t> nearbyDoor(Vec2 from, float range) const;
    // ID is the index into obstacles(). Locked doors reject open requests.
    // Supply all actor bodies when closing a door, to prevent trapping them.
    bool setDoorOpen(std::size_t id, bool open, const std::vector<Rect>& actors = {});
    void resetDoors(); // Call only as part of resetting the entire mission.

private:
    friend class Mission;
    void unlockDoor(std::size_t id);

    World() = default;
    float width_{}, height_{}, tileSize_{};
    Vec2 playerSpawn_{};
    std::vector<Vec2> guardSpawns_;
    std::vector<Patrol> patrols_;
    std::vector<CameraPlacement> cameras_;
    std::vector<Obstacle> obstacles_;
    std::vector<std::size_t> lockedDoorSpawns_;
    std::vector<Pickup> pickupSpawns_;
    std::optional<Rect> extractionZone_;
};

// Turns a center-position spawn into an actor AABB.
Rect centeredBody(Vec2 center, float width, float height);
Vec2 center(Rect body);
} // namespace shadow
