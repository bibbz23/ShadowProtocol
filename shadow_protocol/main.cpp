#include "WorldScene.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

int main(int argc, char** argv) {
    try {
        const auto directory = std::filesystem::absolute(argv[0]).parent_path() / "shadow_levels";
        const std::string_view selection = argc > 1 ? argv[1] : shadow::levels.front().id;
        if (const auto* level = shadow::findLevel(selection)) {
            WorldScene::selectLevel(level->id, directory);
            std::cout << level->name << '\n' << level->briefing << '\n';
        } else {
            // Keep the explicit map path used for greybox and development maps.
            auto scene = std::make_shared<WorldScene>(std::filesystem::path(argv[1]));
            scene->load();
            GameSystem::set_active_scene(scene);
        }
        // The lab engine still manages the window, update loop and rendering.
        // Disable Box2D for this scene: collision is handled by the AABB world.
        GameSystem::start(960, 528, "Shadow Protocol", 1.f / 60.f, false);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Shadow Protocol: " << error.what() << '\n';
        return 1;
    }
}
