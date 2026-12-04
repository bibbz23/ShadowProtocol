#pragma once
#include <SFML/Audio.hpp>
#include <array>
#include <filesystem>
#include <map>
#include <memory>
#include <string>

namespace shadow {

// Labelled sound buffers, loaded when a scene loads rather than during a frame.
class SoundManager {
public:
    using SoundMap = std::map<std::string, std::shared_ptr<sf::SoundBuffer>>;

    // False means the file was missing or unreadable.
    bool loadSound(const std::filesystem::path& file, const std::string& label);
    // Shares the pointer rather than copying the buffer.
    bool getSound(const std::string& label, std::shared_ptr<sf::SoundBuffer>& buffer) const;
    std::size_t loaded() const { return sounds_.size(); }
    void clear() { sounds_.clear(); }

private:
    SoundMap sounds_;
};

// Each label is <label>.wav in the assets folder.
namespace sfx {
inline constexpr const char* footstep = "footstep";
inline constexpr const char* sprint = "sprint";
inline constexpr const char* crouch = "crouch";
inline constexpr const char* throwEmitter = "throw";
inline constexpr const char* distraction = "distraction";
inline constexpr const char* pickup = "pickup";
inline constexpr const char* locked = "locked";
inline constexpr const char* menuMove = "menu_move";
inline constexpr const char* menuSelect = "menu_select";
} // namespace sfx

// Missing files are skipped, so the game still runs with no audio installed.
class GameAudio {
public:
    static constexpr std::size_t voiceCount = 16;

    // Returns how many effects loaded.
    std::size_t load(const std::filesystem::path& assets);
    void play(const std::string& label);
    void updateMusic(float alert);
    void stopMusic();
    // SFML volumes run from 0 to 100.
    void setEffectsVolume(float volume);
    void setMusicVolume(float volume);
    float effectsVolume() const { return effectsVolume_; }
    float musicVolume() const { return musicVolume_; }

private:
    // Without a pool a sound stops as soon as its sf::Sound goes out of scope.
    sf::Sound* freeVoice();

    SoundManager sounds_;
    std::array<sf::Sound, voiceCount> voices_;
    sf::Music infiltration_;
    sf::Music alarm_;
    bool infiltrationLoaded_ = false;
    bool alarmLoaded_ = false;
    bool alarmPlaying_ = false;
    float effectsVolume_ = 70.f;
    float musicVolume_ = 50.f;
};

} // namespace shadow
