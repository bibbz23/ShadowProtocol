#include "shadow/Levels.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <queue>
#include <stdexcept>

using namespace shadow;

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

Rect body(Vec2 point) { return centeredBody(point, 20.f, 20.f); }

bool samePoint(Vec2 a, Vec2 b) {
    return std::abs(a.x - b.x) < 0.01f && std::abs(a.y - b.y) < 0.01f;
}

// Follow the same cardinal moves as an actor, so the search cannot cross closed doors.
bool reachable(const World& world, Vec2 start, Vec2 goal) {
    const float tile = world.tileSize();
    const auto columns = static_cast<int>(world.width() / tile);
    const auto rows = static_cast<int>(world.height() / tile);
    auto index = [&](Vec2 p) { return static_cast<int>(p.y / tile) * columns + static_cast<int>(p.x / tile); };
    std::vector<bool> seen(columns * rows);
    std::queue<Vec2> pending;
    pending.push(start);
    seen[index(start)] = true;
    const Vec2 moves[]{{tile, 0}, {-tile, 0}, {0, tile}, {0, -tile}};
    while (!pending.empty()) {
        const auto point = pending.front();
        pending.pop();
        if (samePoint(point, goal)) return true;
        for (const auto move : moves) {
            const Vec2 next{point.x + move.x, point.y + move.y};
            if (!samePoint(center(world.move(body(point), move)), next)) continue;
            if (!seen[index(next)]) {
                seen[index(next)] = true;
                pending.push(next);
            }
        }
    }
    return false;
}

void testLevel(const std::filesystem::path& directory, const LevelInfo& info,
               std::size_t guardCount, std::size_t cameraCount) {
    Mission mission(World::load(directory / info.mapFile), info.requirements);
    auto& world = mission.world();
    const auto start = world.playerSpawn();
    check(!world.blocked(body(start)), "player spawn is clear");
    check(world.guardSpawns().size() == guardCount && world.patrols().size() == guardCount,
          "one patrol for every guard");
    check(world.cameras().size() == cameraCount, "camera count");
    for (const auto& camera : world.cameras()) {
        check(!world.blocked(body(camera.position)), "camera placement is clear");
        check(camera.facing.x == -1.f && camera.facing.y == 0.f, "camera faces west");
    }
    for (std::size_t i = 0; i < guardCount; ++i) {
        const auto spawn = world.guardSpawns()[i];
        check(!world.blocked(body(spawn)), "guard spawn is clear");
        auto previous = spawn;
        auto route = world.patrols()[i].waypoints;
        route.push_back(spawn);
        for (const auto point : route) {
            const Vec2 delta{point.x - previous.x, point.y - previous.y};
            if ((delta.x != 0.f && delta.y != 0.f) || samePoint(previous, point) ||
                world.blocked(body(point)) || !samePoint(center(world.move(body(previous), delta)), point)) {
                std::cerr << info.name << " guard " << i + 1 << " from (" << previous.x << ", " << previous.y
                          << ") to (" << point.x << ", " << point.y << ")\n";
                throw std::runtime_error("Patrol leg needs an unobstructed axis-aligned path");
            }
            previous = point;
        }
    }
    check(!world.clearSight(world.guardSpawns().front(), start), "spawn has cover from the first guard");
    check(world.extractionZone().has_value(), "extraction exists");
    const auto exit = center(*world.extractionZone());
    mission.checkExtraction(body(exit));
    check(mission.status().outcome == MissionOutcome::Active, "extraction waits for objectives");

    const auto& pickups = world.pickupSpawns();
    check(pickups.size() == (info.requirements.drive ? 2u : 1u), "pickup count matches requirements");
    Vec2 key{}, drive{};
    for (const auto& pickup : pickups) {
        if (pickup.kind == PickupKind::Keycard) key = center(pickup.bounds);
        else drive = center(pickup.bounds);
    }
    check(reachable(world, start, key), "keycard reachable before opening the door");
    const auto door = std::find_if(world.obstacles().begin(), world.obstacles().end(),
        [](const Obstacle& obstacle) { return obstacle.locked; });
    check(door != world.obstacles().end(), "level has a locked door");
    const auto gate = center(door->bounds);
    const Vec2 approach{gate.x - world.tileSize(), gate.y};
    check(reachable(world, key, approach), "locked door reachable from the keycard");
    check(mission.interact(body(approach)) == InteractionResult::KeycardRequired, "door needs the keycard");
    check(!reachable(world, start, info.requirements.drive ? drive : exit), "locked corridor cannot be bypassed");
    check(mission.interact(body(key)) == InteractionResult::KeycardCollected, "keycard collected");
    check(mission.interact(body(approach)) == InteractionResult::DoorToggled && door->open, "gate opens");
    if (info.requirements.drive) {
        check(!mission.status().extractionAvailable, "server extraction requires a drive");
        check(reachable(world, approach, drive), "drive reachable beyond the gate");
        check(mission.interact(body(drive)) == InteractionResult::DriveCollected, "drive collected");
    }
    check(reachable(world, info.requirements.drive ? drive : approach, exit), "extraction route is reachable");
    mission.checkExtraction(body(exit));
    check(mission.status().outcome == MissionOutcome::Completed, "mission can be completed");
    mission.reset();
    check(!mission.status().hasKeycard && !mission.status().hasDrive && mission.status().elapsedSeconds == 0 &&
          mission.status().outcome == MissionOutcome::Active && door->locked && !door->open &&
          mission.remainingPickups().size() == pickups.size(), "mission resets to initial state");
    std::cout << info.name << " verified\n";
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("Provide the levels directory");
        testLevel(argv[1], levels[0], 1, 0);
        testLevel(argv[1], levels[1], 3, 1);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
