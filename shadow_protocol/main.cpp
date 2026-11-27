#include "WorldScene.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

int main(int argc, char** argv) {
    try {
        // The build copies the map beside the executable. VS Code also sets its working directory there.
        const auto path = argc > 1 ? std::filesystem::path(argv[1])
            : std::filesystem::absolute(argv[0]).parent_path() / "shadow_levels" / "greybox.txt";
        auto scene = std::make_shared<WorldScene>(path);
        scene->load();
        GameSystem::set_active_scene(scene);
        // The lab engine still manages the window, update loop and rendering.
        // Disable Box2D for this scene: collision is handled by the AABB world.
        GameSystem::start(960, 528, "Shadow Protocol - P1", 1.f / 60.f, false);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Shadow Protocol: " << error.what() << '\n';
        return 1;
    }
}
