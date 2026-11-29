#include "shadow/Mission.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace shadow {
namespace {
constexpr float interactionRange = 24.f;
}

Mission::Mission(World world, std::optional<MissionRequirements> requirements)
    : world_(std::move(world)) {
    MissionRequirements available;
    for (const auto& pickup : world_.pickupSpawns()) {
        if (pickup.kind == PickupKind::Keycard) available.keycard = true;
        if (pickup.kind == PickupKind::Drive) available.drive = true;
    }
    requirements_ = requirements.value_or(available);
    if ((requirements_.keycard && !available.keycard) || (requirements_.drive && !available.drive))
        throw std::invalid_argument("Mission requires a pickup missing from the level");
    reset();
}

MissionStatus Mission::status() const {
    const bool keycardNeeded = requirements_.keycard && !hasKeycard_;
    const bool driveNeeded = requirements_.drive && !hasDrive_;
    const bool extractionAvailable = world_.extractionZone() && !keycardNeeded && !driveNeeded;
    auto objective = MissionObjective::None;
    if (outcome_ == MissionOutcome::Active) {
        if (keycardNeeded) objective = MissionObjective::CollectKeycard;
        else if (driveNeeded) objective = MissionObjective::CollectDrive;
        else if (extractionAvailable) objective = MissionObjective::ReachExtraction;
    }
    return {objective, outcome_, elapsedSeconds_, hasKeycard_, hasDrive_, extractionAvailable, paused_};
}

InteractionResult Mission::interact(Rect player, const std::vector<Rect>& guards) {
    if (!isRunning()) return InteractionResult::None;

    // Pick the nearest visible pickup in range before falling back to door interaction.
    const auto from = center(player);
    auto nearest = remainingPickups_.end();
    float bestDistance = interactionRange * interactionRange;
    for (auto it = remainingPickups_.begin(); it != remainingPickups_.end(); ++it) {
        const auto target = center(it->bounds);
        const float dx = target.x - from.x;
        const float dy = target.y - from.y;
        const float distance = dx * dx + dy * dy;
        if (distance > bestDistance || (nearest != remainingPickups_.end() && distance == bestDistance))
            continue;
        if (!world_.clearSight(from, target)) continue;
        nearest = it;
        bestDistance = distance;
    }
    if (nearest != remainingPickups_.end()) {
        const auto kind = nearest->kind;
        remainingPickups_.erase(nearest);
        if (kind == PickupKind::Keycard) {
            hasKeycard_ = true;
            return InteractionResult::KeycardCollected;
        }
        hasDrive_ = true;
        return InteractionResult::DriveCollected;
    }

    const auto doorId = world_.nearbyDoor(from, interactionRange);
    if (!doorId) return InteractionResult::None;
    const auto& door = world_.obstacles()[*doorId];
    if (door.locked) {
        if (!hasKeycard_) return InteractionResult::KeycardRequired;
        world_.unlockDoor(*doorId);
    }
    auto actors = guards;
    actors.push_back(player);
    if (!world_.setDoorOpen(*doorId, !door.open, actors)) return InteractionResult::DoorOccupied;
    return InteractionResult::DoorToggled;
}

void Mission::advanceTime(double seconds) {
    if (isRunning() && std::isfinite(seconds) && seconds > 0.0) elapsedSeconds_ += seconds;
}

void Mission::checkExtraction(Rect player) {
    if (isRunning() && status().extractionAvailable && overlaps(player, *world_.extractionZone()))
        outcome_ = MissionOutcome::Completed;
}

void Mission::setPaused(bool paused) {
    if (outcome_ == MissionOutcome::Active) paused_ = paused;
}

void Mission::reportPlayerCaught() {
    if (isRunning()) outcome_ = MissionOutcome::Failed;
}

void Mission::reset() {
    remainingPickups_ = world_.pickupSpawns();
    world_.resetDoors();
    outcome_ = MissionOutcome::Active;
    elapsedSeconds_ = 0.0;
    hasKeycard_ = hasDrive_ = paused_ = false;
}

} // namespace shadow
