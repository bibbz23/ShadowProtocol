#pragma once

#include "shadow/World.hpp"

namespace shadow {

enum class MissionOutcome { Active, Completed, Failed };
enum class MissionObjective { CollectKeycard, CollectDrive, ReachExtraction, None };
enum class InteractionResult { None, KeycardCollected, DriveCollected, KeycardRequired, DoorOccupied, DoorToggled };

struct MissionRequirements {
    bool keycard = false;
    bool drive = false;
};

struct MissionStatus {
    MissionObjective objective;
    MissionOutcome outcome;
    double elapsedSeconds;
    bool hasKeycard;
    bool hasDrive;
    bool extractionAvailable;
    bool paused;
};

class Mission {
public:
    // By default, each type of pickup placed in the map is an extraction requirement.
    explicit Mission(World world, std::optional<MissionRequirements> requirements = std::nullopt);

    World& world() { return world_; }
    const World& world() const { return world_; }
    const std::vector<Pickup>& remainingPickups() const { return remainingPickups_; }
    MissionStatus status() const;
    bool isRunning() const { return outcome_ == MissionOutcome::Active && !paused_; }

    // Supply the guards' current bodies so a closing door cannot overlap them.
    InteractionResult interact(Rect player, const std::vector<Rect>& guards = {});
    void advanceTime(double seconds);
    void checkExtraction(Rect player);
    void setPaused(bool paused);
    void reportPlayerCaught();
    void reset();

private:
    World world_;
    MissionRequirements requirements_;
    std::vector<Pickup> remainingPickups_;
    MissionOutcome outcome_ = MissionOutcome::Active;
    double elapsedSeconds_ = 0.0;
    bool hasKeycard_ = false;
    bool hasDrive_ = false;
    bool paused_ = false;
};

} // namespace shadow
