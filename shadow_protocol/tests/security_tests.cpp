#include "shadow/Security.hpp"
#include "shadow/Levels.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace shadow;

static void check(bool c, const char* message) { if (!c) throw std::runtime_error(message); }
static float distance(Vec2 a, Vec2 b) { return std::hypot(a.x - b.x, a.y - b.y); }

static std::vector<Guard> makeGuards(const World& w) {
    std::vector<Guard> guards;
    for (std::size_t i = 0; i < w.guardSpawns().size(); ++i)
        guards.emplace_back(w.guardSpawns()[i], i < w.patrols().size() ? w.patrols()[i] : Patrol{{1, 0}, {}});
    return guards;
}

int main(int argc, char** argv) {
    try {
        check(argc == 2, "level directory required");
        const float dt = 1.f / 60;
        for (const auto& level : levels) {
            auto w = World::load(std::filesystem::path(argv[1]) / level.mapFile);
            auto guards = makeGuards(w);
            Security cameras;
            cameras.reset(w);
            const auto player = centeredBody(w.playerSpawn(), 20, 20);
            SecurityContext context{&w, player, false};

            check(guards.size() == w.guardSpawns().size(), "guard count");
            check(cameras.cameras().size() == w.cameras().size(), "camera count");
            check(!visible(w, center(guards[0].getBody()), guards[0].getFacing(), center(player), 155, .65f), "spawn hidden");

            bool moved = false;
            const auto original = center(guards[0].getBody());
            const auto cameraFacing = cameras.cameras().empty() ? Vec2{} : cameras.cameras()[0].facing;
            for (int i = 0; i < 600; ++i) {
                context.alarm = cameras.updateCameras(dt, w, player);
                for (auto& g : guards) {
                    g.update(dt, context);
                    check(!w.blocked(g.getBody()), "patrol entered obstacle");
                }
                moved |= distance(center(guards[0].getBody()), original) > 32;
            }
            check(moved, "autonomous patrol did not move");
            if (!cameras.cameras().empty())
                check(distance(cameraFacing, cameras.cameras()[0].facing) > .02f, "camera does not rotate");

            auto& g = guards[0];
            g.reset();
            const auto pos = center(g.getBody());
            g.hear({1, pos, 100, NoiseSource::Distraction, 1});
            check(g.getState() == GuardState::Investigate, "guard does not hear noise");
            check(g.update(dt, SecurityContext{&w, g.getBody(), false}), "contact should catch player");
            g.reset();
            check(g.getAwareness() == 0 && g.getState() == GuardState::Patrol, "reset guard");
            std::cout << level.name << " security checks passed\n";
        }
        auto w = World::load(std::filesystem::path(argv[1]) / levels[0].mapFile);

        // Guard-to-guard collision: a guard must wait for another guard in its way
        {
            Vec2 spawn = w.guardSpawns()[0];
            Rect startBody = centeredBody(spawn, GUARD_SIZE, GUARD_SIZE);

            // Find a direction the guard can walk 64px in a straight line
            Vec2 offsets[4] = {{64, 0}, {-64, 0}, {0, 64}, {0, -64}};
            Vec2 goal = spawn;
            for (int i = 0; i < 4; i++) {
                Vec2 p{spawn.x + offsets[i].x, spawn.y + offsets[i].y};
                if (distance(w.clipTravel(startBody, p), p) < 0.02f) { goal = p; break; }
            }
            check(goal.x != spawn.x || goal.y != spawn.y, "no free direction for collision test");

            Guard walker(spawn, Patrol{{1, 0}, {goal}}, 0);
            Vec2 middle{(spawn.x + goal.x) / 2, (spawn.y + goal.y) / 2};
            Rect blocker = centeredBody(middle, GUARD_SIZE, GUARD_SIZE);
            Rect farPlayer{-1000, -1000, 20, 20};

            SecurityContext ctx{&w, farPlayer, false};
            ctx.guardBodies = {walker.getBody(), blocker};
            for (int i = 0; i < 30; i++) {   // 0.5 s, less than the give-way time
                ctx.guardBodies[0] = walker.getBody();
                walker.update(dt, ctx);
                check(!overlaps(walker.getBody(), blocker), "guard walked into another guard");
            }
            bool passed = false;
            for (int i = 0; i < 180; i++) {  // 3 s, the guard should give way and carry on
                ctx.guardBodies[0] = walker.getBody();
                walker.update(dt, ctx);
                passed |= overlaps(walker.getBody(), blocker);
            }
            check(passed, "guard stuck forever behind another guard");
            std::cout << "guard collision checks passed\n";
        }

        const auto pos = w.guardSpawns()[0];
        check(visible(w, pos, {1, 0}, {pos.x + 32, pos.y}, 155, .65f), "clear forward sight");
        check(!visible(w, pos, {-1, 0}, {pos.x + 32, pos.y}, 155, .65f), "behind guard");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

