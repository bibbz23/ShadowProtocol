#include "shadow/Levels.hpp"
#include "shadow/PlayerFeedback.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace shadow;

namespace {
void check(bool passed, const char* message) {
    if (!passed) throw std::runtime_error(message);
}

void tick(PlayerFeedback& feedback, const World& world, float dt) {
    feedback.step(dt, world, world.playerSpawn(), world.playerSpawn(), MovementMode::Walk);
}

void testLevel(const std::filesystem::path& directory, const LevelInfo& level) {
    const auto world = World::load(directory / level.mapFile);
    const auto start = world.playerSpawn();
    const Vec2 direction = level.requirements.drive ? Vec2{0.f, 1.f} : Vec2{1.f, 0.f};
    PlayerFeedback feedback({64.f, 100.f, 96.f});
    check(feedback.throwEmitter(start, start) == ThrowResult::Ignored, "zero distance throw ignored");
    check(feedback.throwEmitter(start, {start.x + 500.f * direction.x, start.y + 500.f * direction.y})
          == ThrowResult::Thrown, "throw accepted");
    check(feedback.cooldownRemaining() == 8.f, "cooldown starts at eight seconds");
    check(feedback.throwEmitter(start, {start.x, start.y + 16.f}) == ThrowResult::OnCooldown, "cooldown blocks throw");
    tick(feedback, world, 0.1f);
    check(feedback.projectile() && feedback.noiseEvents().empty(), "visible travel with no premature noise");
    const auto inFlight = center(*feedback.projectile());
    check(std::hypot(inFlight.x - start.x, inFlight.y - start.y) == 10.f, "configured travel speed");
    tick(feedback, world, 1.f);
    check(!feedback.projectile() && feedback.noiseEvents().size() == 1, "landing creates one noise");
    const auto landed = feedback.noiseEvents().front();
    check(landed.source == NoiseSource::Distraction && landed.radius == 96.f, "landing carries source and configured radius");
    check(std::abs(std::hypot(landed.position.x - start.x, landed.position.y - start.y) - 64.f) < 0.02f,
          "maximum range applied in open space");
    check(canHear(landed, {landed.position.x + 96.f, landed.position.y}) &&
          !canHear(landed, {landed.position.x + 97.f, landed.position.y}), "hearing range is inclusive");
    tick(feedback, world, 0.1f);
    check(feedback.noiseEvents().size() == 1 && feedback.noiseEvents().front().id == landed.id,
          "landing is not repeated");
    tick(feedback, world, 1.1f);
    check(feedback.noiseEvents().empty(), "noise expires");
    feedback.advanceCooldown(7.75f);
    check(feedback.cooldownRemaining() == 0.25f, "cooldown tracks elapsed active time");
    feedback.advanceCooldown(0.25f);
    check(feedback.cooldownRemaining() == 0.f, "cooldown ends at eight seconds");

    for (const auto& door : world.obstacles()) {
        if (!door.locked) continue;
        const auto gate = center(door.bounds);
        const Vec2 approach{gate.x - world.tileSize(), gate.y};
        check(feedback.throwEmitter(approach, {gate.x + world.tileSize(), gate.y}) == ThrowResult::Thrown,
              "throw towards locked door accepted");
        tick(feedback, world, 1.f);
        check(!feedback.projectile() && feedback.noiseEvents().size() == 1, "locked door stops emitter");
        const Vec2 stop = feedback.noiseEvents().front().position;
        check(stop.x + 4.f <= door.bounds.x && !world.blocked(centeredBody(stop, 8.f, 8.f)),
              "locked-door landing stays outside the obstacle");
    }

    feedback.reset();
    check(feedback.cooldownRemaining() == 0.f && feedback.noiseEvents().empty(), "reset clears cooldown and noise");
    check(feedback.throwEmitter(start, {start.x - 500.f, start.y - 500.f}) == ThrowResult::Thrown, "new run can throw");
    tick(feedback, world, 1.f);
    const auto stopped = feedback.noiseEvents().front().position;
    check(!world.blocked(centeredBody(stopped, 8.f, 8.f)) &&
          std::abs(stopped.x - world.tileSize() - 4.f) < 0.02f &&
          std::abs((start.x - stopped.x) - (start.y - stopped.y)) < 0.01f, "diagonal sweep stops at wall without sliding");

    feedback.reset();
    feedback.throwEmitter(start, {start.x + 25.f, start.y});
    feedback.reset();
    check(!feedback.projectile() && feedback.noiseEvents().empty() && feedback.cooldownRemaining() == 0.f,
          "reset clears in-flight projectile");
}

void testFootsteps(const World& world) {
    PlayerFeedback feedback;
    const Vec2 p{80.f, 80.f};
    float radii[3]{};
    const MovementMode modes[]{MovementMode::Crouch, MovementMode::Walk, MovementMode::Sprint};
    const NoiseSource sources[]{NoiseSource::Crouching, NoiseSource::Walking, NoiseSource::Sprinting};
    for (int i = 0; i < 3; ++i) {
        feedback.reset();
        for (int step = 0; step < 20; ++step)
            feedback.step(0.016f, world, p, p, modes[i]);
        feedback.step(0.016f, world, p, {p.x + 20.f, p.y}, modes[i]);
        check(feedback.noiseEvents().empty(), "idle and short movement do not spam events");
        feedback.step(0.016f, world, {p.x + 20.f, p.y}, {p.x + 36.f, p.y}, modes[i]);
        check(feedback.noiseEvents().size() == 1 && feedback.noiseEvents().front().source == sources[i],
              "stride produces the matching movement noise");
        radii[i] = feedback.noiseEvents().front().radius;
        tick(feedback, world, 1.f);
        check(feedback.noiseEvents().empty(), "footstep expires");
    }
    check(radii[0] < radii[1] && radii[1] < radii[2], "crouching is quieter and sprinting is louder");
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("Provide the levels directory");
        const std::filesystem::path directory(argv[1]);
        for (const auto& level : levels) testLevel(directory, level);
        testFootsteps(World::load(directory / levels.front().mapFile));
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
