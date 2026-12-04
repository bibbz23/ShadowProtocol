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
        const auto aim = shadow::Vec2{200.f, 80.f};
        int throws = 0;
        loading->setFeedbackCallback([&](WorldScene::FeedbackEvent event, const shadow::NoiseEvent*) {
            if (event == WorldScene::FeedbackEvent::DistractionThrown) ++throws;
        });
        if (loading->throwDistraction(aim) != shadow::ThrowResult::Thrown || throws != 1)
            throw std::runtime_error("Scene throw and feedback callback");
        loading->restartMission();
        if (loading->playerFeedback().projectile() || loading->playerFeedback().cooldownRemaining() != 0.f)
            throw std::runtime_error("Restart clears in-flight emitter and cooldown");
        loading->throwDistraction(aim);
        loading->setMissionPaused(true);
        if (loading->throwDistraction(aim) != shadow::ThrowResult::Ignored ||
            loading->playerFeedback().cooldownRemaining() != 8.f)
            throw std::runtime_error("Paused scene preserves cooldown and ignores throw");
        try {
            WorldScene::selectLevel("server-wing", std::filesystem::path(argv[1]) / "missing");
            throw std::logic_error("Missing map unexpectedly loaded");
        } catch (const std::runtime_error&) {
            if (GameSystem::get_active_scene() != loading || !loading->missionStatus().paused)
                throw std::logic_error("Failed load replaced the active scene");
        }

        auto server = WorldScene::selectLevel("server-wing", argv[1]);
        if (loading->playerFeedback().projectile() || server->playerFeedback().projectile() ||
            server->playerFeedback().cooldownRemaining() != 0.f || !server->playerFeedback().noiseEvents().empty())
            throw std::runtime_error("Changing levels clears emitter and feedback state");
        const auto status = server->missionStatus();
        if (GameSystem::get_active_scene() != server || server->guardBodies().size() != 3 ||
            !server->levelInfo()->requirements.drive || status.paused || status.hasKeycard ||
            status.hasDrive || status.elapsedSeconds != 0 || status.outcome != shadow::MissionOutcome::Active)
            throw std::runtime_error("Server Wing must start as a fresh scene");
        server->reportPlayerCaught();
        {
            auto& guard = server->guards().front()->guard();
            auto body = guard.getBody();
            body.x += 32.f;
            guard.setBody(body);
        }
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
