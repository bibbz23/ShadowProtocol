#include "shadow/World.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace shadow;
int main(int argc, char** argv) {
    int count = 0;
    auto check = [&](bool condition, const char* name) {
        if (!condition) throw std::runtime_error(name);
        ++count;
        std::cout << "PASS: " << name << '\n';
    };
    try {
        if (argc != 2) throw std::runtime_error("Provide the P1 world test map path");
        World world = World::load(argv[1]);
        check(world.width() == 640 && world.height() == 352, "map dimensions");
        check(world.playerSpawn().x == 48 && world.playerSpawn().y == 48, "player spawn");
        check(world.guardSpawns().size() == 1, "guard spawn loaded");
        Rect player = centeredBody(world.playerSpawn(), 20, 20);
        check(!world.blocked(player), "player starts clear");
        check(!world.blocked(centeredBody(world.guardSpawns().front(), 20, 20)), "guard starts clear");
        check(!overlaps({0,0,10,10},{10,0,10,10}), "touching AABBs do not overlap");
        check(overlaps({0,0,10,10},{9,9,10,10}), "overlapping AABBs detected");
        check(world.blocked({-1,50,20,20}), "world bounds");
        Rect right = world.move(player, {1000,0});
        check(right.x == 300 && !world.blocked(right), "large displacement cannot tunnel through wall");
        Rect left = world.move(player, {-1000,0});
        check(left.x == 32, "left wall stops movement");
        Rect up = world.move(player, {0,-1000});
        check(up.y == 32, "top wall stops movement");
        Rect down = world.move(player, {0,1000});
        check(down.y == 300, "bottom wall stops movement");
        Rect slide = world.move(right, {100,40});
        check(slide.x == right.x && slide.y == right.y+40 && !world.blocked(slide), "slides along wall");
        Rect crate = world.move({70,102,20,20},{200,0});
        check(crate.x == 108 && !world.blocked(crate), "crate blocks motion");
        check(!world.clearSight({100,112},{200,112}), "crate blocks sight");
        check(!world.clearSight({280,48},{400,48}), "wall blocks sight");
        check(world.clearSight({48,48},{200,48}), "unobstructed sight");
        check(!world.clearSight({280,144},{400,144}), "closed door blocks sight");
        std::size_t id = 0;
        while (id < world.obstacles().size() && world.obstacles()[id].kind != Kind::Door) ++id;
        check(!world.nearbyDoor(world.playerSpawn(), 24.f), "spawn is outside interaction range");
        check(!world.nearbyDoor({295,144}, 24.f), "door just beyond interaction range is ignored");
        check(world.nearbyDoor({296,144}, 24.f) == id, "closed door at the interaction boundary is reachable");
        check(!world.nearbyDoor({316,120}, 24.f), "adjacent wall blocks interaction with the door");
        Rect approach{270,134,20,20};
        check(world.move(approach,{200,0}).x == 300, "closed door blocks motion");
        check(world.setDoorOpen(id,true), "door opens");
        check(world.nearbyDoor({336,144}, 24.f) == id, "open door remains an interaction target");
        check(world.clearSight({280,144},{400,144}), "open door permits sight");
        check(world.move(approach,{130,0}).x == 400, "open door permits movement");
        check(!world.setDoorOpen(id,false,{{326,134,20,20}}), "door cannot close on an actor");
        check(world.obstacles()[id].open, "door remains open after rejected close");
        check(world.setDoorOpen(id,false,{approach}), "door closes when clear");
        check(world.setDoorOpen(id,true), "door reopens");
        world.resetDoors();
        check(!world.obstacles()[id].open, "door reset");
        check(!world.setDoorOpen(world.obstacles().size(),true), "invalid door id rejected");
        bool rejected = false;
        try { World::load("nonexistent-level-p1.txt"); } catch (const std::runtime_error&) { rejected = true; }
        check(rejected, "missing file rejected");
        rejected = false;
        try { World::load(argv[1],0); } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "invalid tile size rejected");
        rejected = false;
        try { world.move({0,0,20,20},{1,0}); } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "invalid starting body rejected");
        std::cout << count << " checks passed.\n";
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
