#include "shadow/World.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace shadow {
namespace {
bool solid(const Obstacle& o) { return o.kind != Kind::Door || !o.open; }
Vec2 facingDirection(char direction) {
    switch (direction) {
    case 'N': return {0, -1};
    case 'E': return {1, 0};
    case 'S': return {0, 1};
    case 'W': return {-1, 0};
    default: throw std::runtime_error("Level direction must be N, E, S or W");
    }
}
bool valid(Rect r) {
    return std::isfinite(r.x) && std::isfinite(r.y) && std::isfinite(r.w) &&
           std::isfinite(r.h) && r.w > 0 && r.h > 0;
}
bool intervalOverlap(float a, float aEnd, float b, float bEnd) {
    return a < bEnd && aEnd > b;
}
// Slab intersection: clip the parameter t of a finite line segment to the box.
std::optional<float> segmentEntry(Rect r, Vec2 a, Vec2 b) {
    float low = 0.f, high = 1.f;
    auto clip = [&](float origin, float delta, float minimum, float maximum) {
        if (delta == 0.f) return origin >= minimum && origin <= maximum;
        float t1 = (minimum - origin) / delta;
        float t2 = (maximum - origin) / delta;
        if (t1 > t2) std::swap(t1, t2);
        low = std::max(low, t1);
        high = std::min(high, t2);
        return low <= high;
    };
    if (!clip(a.x, b.x - a.x, r.x, r.x + r.w) ||
        !clip(a.y, b.y - a.y, r.y, r.y + r.h)) return std::nullopt;
    return low;
}
bool hitsSegment(Rect r, Vec2 a, Vec2 b) { return segmentEntry(r, a, b).has_value(); }
} // namespace

bool overlaps(Rect a, Rect b) {
    return intervalOverlap(a.x, a.x + a.w, b.x, b.x + b.w) &&
           intervalOverlap(a.y, a.y + a.h, b.y, b.y + b.h);
}
Rect centeredBody(Vec2 p, float w, float h) { return {p.x-w/2, p.y-h/2, w, h}; }
Vec2 center(Rect r) { return {r.x+r.w/2, r.y+r.h/2}; }

World World::load(const std::filesystem::path& file, float tileSize) {
    if (!std::isfinite(tileSize) || tileSize <= 0) throw std::invalid_argument("Invalid tile size");
    std::ifstream input(file);
    if (!input) throw std::runtime_error("Cannot open level: " + file.string());
    World world;
    world.tileSize_ = tileSize;
    std::string line;
    std::size_t columns = 0, row = 0, players = 0;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) break; // Optional placement records follow the grid.
        if (row == 0) columns = line.size();
        if (columns == 0 || line.size() != columns)
            throw std::runtime_error("Empty or uneven level row " + std::to_string(row + 1));
        for (std::size_t col = 0; col < columns; ++col) {
            Rect tile{static_cast<float>(col)*tileSize, static_cast<float>(row)*tileSize, tileSize, tileSize};
            switch (line[col]) {
            case '#': world.obstacles_.push_back({tile, Kind::Wall}); break;
            case 'C': world.obstacles_.push_back({tile, Kind::Crate}); break;
            case 'S': world.obstacles_.push_back({tile, Kind::Cabinet}); break;
            case 'D': world.obstacles_.push_back({tile, Kind::Door}); break;
            case 'L':
                world.lockedDoorSpawns_.push_back(world.obstacles_.size());
                world.obstacles_.push_back({tile, Kind::Door, false, true});
                break;
            case 'K':
            case 'V': {
                const auto kind = line[col] == 'K' ? PickupKind::Keycard : PickupKind::Drive;
                const float size = tileSize * 0.375f;
                world.pickupSpawns_.push_back({centeredBody(center(tile), size, size), kind});
                break;
            }
            case 'X':
                if (world.extractionZone_) throw std::runtime_error("Level has multiple extraction zones");
                world.extractionZone_ = tile;
                break;
            case 'P': world.playerSpawn_ = center(tile); ++players; break;
            case 'G': world.guardSpawns_.push_back(center(tile)); break;
            case '.': break;
            default: throw std::runtime_error("Unknown level tile at row " + std::to_string(row + 1) + ", column " + std::to_string(col + 1));
            }
        }
        ++row;
    }
    if (input.bad() || row == 0 || players != 1)
        throw std::runtime_error("Level must contain exactly one player spawn and be readable");
    world.width_ = static_cast<float>(columns)*tileSize;
    world.height_ = static_cast<float>(row)*tileSize;
    if (!std::isfinite(world.width_) || !std::isfinite(world.height_))
        throw std::runtime_error("Level dimensions exceed supported range");

    while (std::getline(input, line)) {
        std::istringstream record(line);
        std::string kind;
        if (!(record >> kind)) continue;
        char direction;
        if (!(record >> direction)) throw std::runtime_error("Missing placement direction");
        const auto facing = facingDirection(direction);
        auto readPoint = [&]() {
            std::size_t x, y;
            if (!(record >> x >> y) || x >= columns || y >= row)
                throw std::runtime_error("Invalid placement coordinates");
            return Vec2{(x + 0.5f) * tileSize, (y + 0.5f) * tileSize};
        };
        if (kind == "camera") {
            const auto position = readPoint();
            if (!(record >> std::ws).eof() || world.blocked(centeredBody(position, tileSize / 2, tileSize / 2)))
                throw std::runtime_error("Camera must have one unobstructed position");
            world.cameras_.push_back({position, facing});
        } else if (kind == "patrol") {
            Patrol patrol{facing, {readPoint()}};
            while (!(record >> std::ws).eof()) patrol.waypoints.push_back(readPoint());
            world.patrols_.push_back(std::move(patrol));
        } else {
            throw std::runtime_error("Unknown level placement: " + kind);
        }
    }
    if (input.bad()) throw std::runtime_error("Cannot read level placements");
    if (!world.patrols_.empty() && world.patrols_.size() != world.guardSpawns_.size())
        throw std::runtime_error("Supply one patrol per guard, in spawn order");
    return world;
}

bool World::blocked(Rect b) const {
    if (!valid(b) || b.x < 0 || b.y < 0 || b.x + b.w > width_ || b.y + b.h > height_) return true;
    for (const auto& o : obstacles_) if (solid(o) && overlaps(b, o.bounds)) return true;
    return false;
}

Rect World::move(Rect b, Vec2 d) const {
    if (blocked(b) || !std::isfinite(d.x) || !std::isfinite(d.y))
        throw std::invalid_argument("Invalid actor body or displacement");
    // Clip against every obstacle crossed on each axis, not just the endpoint.
    // Set the coordinate directly at the boundary to avoid accumulated rounding.
    float targetX = std::clamp(b.x + d.x, 0.f, width_ - b.w);
    for (const auto& o : obstacles_) {
        if (!solid(o)) continue;
        const Rect r = o.bounds;
        if (!intervalOverlap(b.y, b.y + b.h, r.y, r.y + r.h)) continue;
        if (d.x > 0 && b.x + b.w <= r.x) targetX = std::min(targetX, r.x - b.w);
        if (d.x < 0 && b.x >= r.x + r.w) targetX = std::max(targetX, r.x + r.w);
    }
    b.x = targetX;
    float targetY = std::clamp(b.y + d.y, 0.f, height_ - b.h);
    for (const auto& o : obstacles_) {
        if (!solid(o)) continue;
        const Rect r = o.bounds;
        if (!intervalOverlap(b.x, b.x + b.w, r.x, r.x + r.w)) continue;
        if (d.y > 0 && b.y + b.h <= r.y) targetY = std::min(targetY, r.y - b.h);
        if (d.y < 0 && b.y >= r.y + r.h) targetY = std::max(targetY, r.y + r.h);
    }
    b.y = targetY;
    return b;
}

Vec2 World::clipTravel(Rect body, Vec2 target) const {
    const auto from = center(body);
    const float dx = target.x - from.x, dy = target.y - from.y;
    const float distance = std::hypot(dx, dy);
    if (!std::isfinite(distance) || distance == 0.f || blocked(body)) return from;
    const float halfWidth = body.w / 2.f, halfHeight = body.h / 2.f;
    float limit = 1.f;
    if (dx > 0.f) limit = std::min(limit, (width_ - halfWidth - from.x) / dx);
    if (dx < 0.f) limit = std::min(limit, (halfWidth - from.x) / dx);
    if (dy > 0.f) limit = std::min(limit, (height_ - halfHeight - from.y) / dy);
    if (dy < 0.f) limit = std::min(limit, (halfHeight - from.y) / dy);
    for (const auto& obstacle : obstacles_) {
        if (!solid(obstacle)) continue;
        const auto r = obstacle.bounds;
        // Expand solids by the projectile half-size to sweep its full footprint.
        const Rect expanded{r.x - halfWidth, r.y - halfHeight, r.w + body.w, r.h + body.h};
        if (const auto entry = segmentEntry(expanded, from, target)) limit = std::min(limit, *entry);
    }
    if (limit < 1.f) limit = std::max(0.f, limit - 0.01f / distance);
    return {from.x + dx * limit, from.y + dy * limit};
}

bool World::clearSight(Vec2 a, Vec2 b) const {
    auto inside = [&](Vec2 p) { return p.x >= 0 && p.y >= 0 && p.x < width_ && p.y < height_; };
    if (!inside(a) || !inside(b)) return false;
    for (const auto& o : obstacles_) if (solid(o) && hitsSegment(o.bounds, a, b)) return false;
    return true;
}

std::optional<std::size_t> World::nearbyDoor(Vec2 from, float range) const {
    std::optional<std::size_t> nearest;
    float bestDistance = range * range;
    for (std::size_t i = 0; i < obstacles_.size(); ++i) {
        const auto& door = obstacles_[i];
        if (door.kind != Kind::Door) continue;

        const Rect bounds = door.bounds;
        const Vec2 closest{
            std::clamp(from.x, bounds.x, bounds.x + bounds.w),
            std::clamp(from.y, bounds.y, bounds.y + bounds.h)
        };
        const float dx = closest.x - from.x;
        const float dy = closest.y - from.y;
        const float distance = dx * dx + dy * dy;
        if (distance > bestDistance || (nearest && distance == bestDistance)) continue;

        // Ignore the target door itself so this also works when it is closed.
        const Vec2 target = center(bounds);
        const bool obstructed = std::any_of(obstacles_.begin(), obstacles_.end(),
            [&](const Obstacle& obstacle) {
                return &obstacle != &door && solid(obstacle) &&
                       hitsSegment(obstacle.bounds, from, target);
            });
        if (obstructed) continue;
        nearest = i;
        bestDistance = distance;
    }
    return nearest;
}

bool World::setDoorOpen(std::size_t id, bool open, const std::vector<Rect>& actors) {
    if (id >= obstacles_.size() || obstacles_[id].kind != Kind::Door) return false;
    auto& door = obstacles_[id];
    if (open && door.locked) return false;
    if (!open) for (Rect b : actors) if (overlaps(b, door.bounds)) return false;
    door.open = open;
    return true;
}
void World::unlockDoor(std::size_t id) { obstacles_[id].locked = false; }

void World::resetDoors() {
    for (auto& o : obstacles_) if (o.kind == Kind::Door) o.open = false;
    for (auto id : lockedDoorSpawns_) obstacles_[id].locked = true;
}
} // namespace shadow
