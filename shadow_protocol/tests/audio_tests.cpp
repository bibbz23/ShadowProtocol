#include "../Audio.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <vector>

// Needs a sound card. SFML opens the audio device for any audio object, including
// sf::SoundBuffer, so this is skipped on build machines that have no sound output.
namespace {
std::filesystem::path writeTone(const std::filesystem::path& file) {
    sf::SoundBuffer buffer;
    const std::vector<sf::Int16> samples(441, 0);
    if (!buffer.loadFromSamples(samples.data(), samples.size(), 1, 44100) ||
        !buffer.saveToFile(file.string()))
        throw std::runtime_error("Could not write the test sound");
    return file;
}
} // namespace

int main() {
    try {
        const auto directory = std::filesystem::temp_directory_path() / "shadow-audio-tests";
        std::filesystem::create_directories(directory);
        const auto tone = writeTone(directory / "tone.wav");

        shadow::SoundManager sounds;
        std::shared_ptr<sf::SoundBuffer> buffer;

        if (sounds.loadSound(directory / "missing.wav", "missing") || sounds.loaded() != 0)
            throw std::runtime_error("A missing file must not load");
        if (sounds.getSound("missing", buffer) || buffer)
            throw std::runtime_error("An unknown label must not return a buffer");

        if (!sounds.loadSound(tone, "tone") || sounds.loaded() != 1)
            throw std::runtime_error("A real file must load once");
        if (!sounds.loadSound(tone, "tone") || sounds.loaded() != 1)
            throw std::runtime_error("Loading the same label again must not duplicate it");

        if (!sounds.getSound("tone", buffer) || !buffer)
            throw std::runtime_error("A loaded label must return its buffer");
        // The manager keeps its own reference.
        if (buffer.use_count() < 2)
            throw std::runtime_error("The buffer must be shared, not copied");

        sounds.clear();
        if (sounds.loaded() != 0)
            throw std::runtime_error("Clearing must empty the manager");

        std::filesystem::remove_all(directory);
        std::cout << "7 checks passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
