#include "../WorldScene.hpp"

#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("Provide the levels directory");
        auto loading = WorldScene::selectLevel("loading-bay", argv[1]);
        if (loading->guardBodies().size() != 1 || !loading->levelInfo() ||
            loading->missionStatus().objective != shadow::MissionObjective::CollectKeycard)
            throw std::runtime_error("Loading Bay initial state");
        loading->setMissionPaused(true);
        try {
            WorldScene::selectLevel("server-wing", std::filesystem::path(argv[1]) / "missing");
            throw std::logic_error("Missing map unexpectedly loaded");
        } catch (const std::runtime_error&) {
            if (GameSystem::get_active_scene() != loading || !loading->missionStatus().paused)
                throw std::logic_error("Failed load replaced the active scene");
        }

        auto server = WorldScene::selectLevel("server-wing", argv[1]);
        const auto status = server->missionStatus();
        if (GameSystem::get_active_scene() != server || server->guardBodies().size() != 3 ||
            !server->levelInfo()->requirements.drive || status.paused || status.hasKeycard ||
            status.hasDrive || status.elapsedSeconds != 0 || status.outcome != shadow::MissionOutcome::Active)
            throw std::runtime_error("Server Wing must start as a fresh scene");
        server->reportPlayerCaught();
        server->guardBodies().front().x += 32.f;
        server->restartMission();
        if (server->missionStatus().outcome != shadow::MissionOutcome::Active ||
            shadow::center(server->guardBodies().front()).x != server->world().guardSpawns().front().x)
            throw std::runtime_error("Restart must restore guard position and outcome");
        auto back = WorldScene::selectLevel("loading-bay", argv[1]);
        if (back == loading || back->guardBodies().size() != 1 || back->missionStatus().paused)
            throw std::runtime_error("Reselecting Loading Bay must start a fresh run");
        GameSystem::clean();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
