#include "shadow/Mission.hpp"

#include <iostream>
#include <stdexcept>

using namespace shadow;

namespace {
Rect bodyAt(Vec2 position) { return centeredBody(position, 20.f, 20.f); }
}

int main(int argc, char** argv) {
    int count = 0;
    auto check = [&](bool condition, const char* name) {
        if (!condition) throw std::runtime_error(name);
        ++count;
        std::cout << "PASS: " << name << '\n';
    };

    try {
        if (argc != 3) throw std::runtime_error("Provide the P3 and P1 map paths");
        Mission mission(World::load(argv[1]));
        auto& world = mission.world();
        check(world.extractionZone().has_value(), "extraction zone loaded");
        check(world.pickupSpawns().size() == 2 && mission.remainingPickups().size() == 2, "both pickups loaded");
        const auto keycard = bodyAt(center(world.pickupSpawns()[0].bounds));
        const auto drive = bodyAt(center(world.pickupSpawns()[1].bounds));
        const auto extraction = bodyAt(center(*world.extractionZone()));
        const auto approach = bodyAt({300.f, 144.f});
        const auto retreat = bodyAt({372.f, 144.f});
        const auto doorway = bodyAt({336.f, 144.f});
        const auto door = world.nearbyDoor(center(approach), 24.f);
        check(door.has_value() && world.obstacles()[*door].locked, "locked door loaded");
        check(mission.status().objective == MissionObjective::CollectKeycard, "initial objective is keycard");
        check(mission.interact(bodyAt(world.playerSpawn())) == InteractionResult::None, "pickups require proximity");
        mission.checkExtraction(extraction);
        check(mission.status().outcome == MissionOutcome::Active && !mission.status().extractionAvailable,
              "extraction is gated at mission start");

        check(mission.interact(approach) == InteractionResult::KeycardRequired, "locked door reports missing keycard");
        check(!world.setDoorOpen(*door, true), "world refuses to open a locked door directly");
        check(world.move(approach, {100.f, 0.f}).x == 300.f, "closed door blocks player from left");
        check(world.move(retreat, {-100.f, 0.f}).x == 352.f, "closed door blocks guard from right");

        mission.advanceTime(1.25);
        mission.setPaused(true);
        mission.advanceTime(10.0);
        check(mission.status().paused && mission.status().elapsedSeconds == 1.25, "timer freezes when paused");
        check(mission.interact(keycard) == InteractionResult::None, "paused mission ignores interaction");
        mission.reportPlayerCaught();
        check(mission.status().outcome == MissionOutcome::Active, "paused mission ignores catch");
        mission.setPaused(false);
        mission.advanceTime(0.75);
        check(mission.status().elapsedSeconds == 2.0, "timer resumes");

        check(mission.interact(keycard) == InteractionResult::KeycardCollected, "keycard collected");
        check(mission.status().hasKeycard && mission.remainingPickups().size() == 1, "keycard enters inventory and disappears");
        check(mission.interact(keycard) == InteractionResult::None, "collected keycard cannot be collected again");
        check(mission.status().objective == MissionObjective::CollectDrive, "objective advances to drive");
        mission.checkExtraction(extraction);
        check(mission.status().outcome == MissionOutcome::Active, "keycard alone does not allow extraction");
        check(mission.interact(approach) == InteractionResult::DoorToggled, "keycard unlocks and opens door");
        check(world.obstacles()[*door].open && !world.obstacles()[*door].locked && mission.status().hasKeycard,
              "unlock persists and keycard is retained");
        check(world.move(approach, {100.f, 0.f}).x == 390.f, "open door permits traversal");
        check(mission.interact(approach, {doorway}) == InteractionResult::DoorOccupied, "door cannot close on guard");
        check(mission.interact(doorway) == InteractionResult::DoorOccupied, "door cannot close on player");
        check(mission.interact(approach) == InteractionResult::DoorToggled && !world.obstacles()[*door].open,
              "unlocked door closes when clear");
        check(mission.interact(approach) == InteractionResult::DoorToggled, "unlocked door reopens");
        const auto driveApproach = world.move(approach, {drive.x - approach.x, 0.f});
        check(mission.interact(driveApproach) == InteractionResult::DriveCollected,
              "player can cross the open door and collect the drive");
        check(mission.status().hasDrive && mission.remainingPickups().empty(), "drive enters inventory and disappears");
        check(mission.status().objective == MissionObjective::ReachExtraction && mission.status().extractionAvailable,
              "drive unlocks extraction objective");
        mission.checkExtraction(driveApproach);
        check(mission.status().outcome == MissionOutcome::Active, "objectives alone do not complete the mission");
        mission.setPaused(true);
        const auto returnPath = world.move(driveApproach, {extraction.x - driveApproach.x, 0.f});
        const auto returnToZone = world.move(returnPath, {0.f, extraction.y - returnPath.y});
        mission.checkExtraction(returnToZone);
        check(mission.status().outcome == MissionOutcome::Active, "paused mission cannot extract");
        mission.setPaused(false);
        mission.checkExtraction(returnToZone);
        check(mission.status().outcome == MissionOutcome::Completed && mission.status().objective == MissionObjective::None,
              "entering enabled extraction wins");
        mission.advanceTime(5.0);
        mission.reportPlayerCaught();
        check(mission.interact(approach) == InteractionResult::None &&
              mission.status().outcome == MissionOutcome::Completed && mission.status().elapsedSeconds == 2.0,
              "win freezes the timer and gameplay actions");

        mission.reset();
        const auto restored = mission.status();
        check(restored.outcome == MissionOutcome::Active && restored.elapsedSeconds == 0.0 && !restored.paused &&
              !restored.hasKeycard && !restored.hasDrive && !restored.extractionAvailable &&
              restored.objective == MissionObjective::CollectKeycard, "restart restores initial mission status");
        check(world.obstacles()[*door].locked && !world.obstacles()[*door].open, "restart closes and relocks door");
        check(mission.interact(keycard) == InteractionResult::KeycardCollected &&
              mission.interact(drive) == InteractionResult::DriveCollected, "restart restores both pickup locations");

        mission.advanceTime(3.0);
        mission.reportPlayerCaught();
        mission.checkExtraction(extraction);
        mission.advanceTime(5.0);
        check(mission.interact(approach) == InteractionResult::None &&
              mission.status().outcome == MissionOutcome::Failed && mission.status().elapsedSeconds == 3.0,
              "catch causes loss and freezes the timer, extraction and interaction");
        mission.reset();
        check(mission.status().outcome == MissionOutcome::Active && mission.status().elapsedSeconds == 0.0,
              "restart works after failure");
        mission.setPaused(true);
        mission.reset();
        check(!mission.status().paused, "restart resumes a paused mission");

        Mission keyOnly(World::load(argv[1]), MissionRequirements{true, false});
        keyOnly.interact(keycard);
        keyOnly.checkExtraction(extraction);
        check(keyOnly.status().outcome == MissionOutcome::Completed && !keyOnly.status().hasDrive,
              "a keycard-only mission can extract without the optional drive");
        Mission driveOnly(World::load(argv[1]), MissionRequirements{false, true});
        check(driveOnly.status().objective == MissionObjective::CollectDrive, "a drive-only mission starts with drive objective");
        driveOnly.interact(drive);
        driveOnly.checkExtraction(extraction);
        check(driveOnly.status().outcome == MissionOutcome::Completed && !driveOnly.status().hasKeycard,
              "a drive-only mission can extract without the optional keycard");
        Mission legacy(World::load(argv[2]));
        legacy.checkExtraction(bodyAt(legacy.world().playerSpawn()));
        check(!legacy.status().extractionAvailable && legacy.status().outcome == MissionOutcome::Active,
              "legacy maps without mission objects remain playable");
        std::cout << count << " checks passed.\n";
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
