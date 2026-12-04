#include "Audio.hpp"

#include <algorithm>
#include <array>

namespace shadow {
namespace {
// Guards reach full alert at 1.0, so swap a bit before that.
constexpr float alarmThreshold = 0.6f;
constexpr const char* infiltrationTrack = "infiltration.ogg";
constexpr const char* alarmTrack = "alarm.ogg";

constexpr std::array<const char*, 9> effectLabels{{
    sfx::footstep, sfx::sprint, sfx::crouch, sfx::throwEmitter, sfx::distraction,
    sfx::pickup, sfx::locked, sfx::menuMove, sfx::menuSelect
}};
} // namespace

bool SoundManager::loadSound(const std::filesystem::path& file, const std::string& label) {
    if (sounds_.find(label) != sounds_.end()) return true;

    auto buffer = std::make_shared<sf::SoundBuffer>();
    if (!buffer->loadFromFile(file.string())) return false;
    sounds_.emplace(label, std::move(buffer));
    return true;
}

bool SoundManager::getSound(const std::string& label, std::shared_ptr<sf::SoundBuffer>& buffer) const {
    const auto it = sounds_.find(label);
    if (it == sounds_.end()) return false;
    buffer = it->second;
    return true;
}

std::size_t GameAudio::load(const std::filesystem::path& assets) {
    std::size_t loaded = 0;
    for (const auto* label : effectLabels)
        if (sounds_.loadSound(assets / (std::string(label) + ".wav"), label)) ++loaded;

    infiltrationLoaded_ = infiltration_.openFromFile((assets / infiltrationTrack).string());
    alarmLoaded_ = alarm_.openFromFile((assets / alarmTrack).string());
    infiltration_.setLoop(true);
    alarm_.setLoop(true);
    infiltration_.setVolume(musicVolume_);
    alarm_.setVolume(musicVolume_);
    for (auto& voice : voices_) voice.setVolume(effectsVolume_);
    return loaded;
}

sf::Sound* GameAudio::freeVoice() {
    for (auto& voice : voices_)
        if (voice.getStatus() != sf::Sound::Playing) return &voice;
    return nullptr;
}

void GameAudio::play(const std::string& label) {
    std::shared_ptr<sf::SoundBuffer> buffer;
    if (!sounds_.getSound(label, buffer)) return;
    auto* voice = freeVoice();
    // Drop the sound rather than cut off one that is already playing.
    if (!voice) return;
    voice->setBuffer(*buffer);
    voice->setVolume(effectsVolume_);
    voice->play();
}

void GameAudio::updateMusic(float alert) {
    if (!infiltrationLoaded_ && !alarmLoaded_) return;
    const bool wantAlarm = alert >= alarmThreshold;
    const bool playing = infiltration_.getStatus() == sf::Music::Playing ||
                         alarm_.getStatus() == sf::Music::Playing;
    if (wantAlarm == alarmPlaying_ && playing) return;

    alarmPlaying_ = wantAlarm;
    infiltration_.stop();
    alarm_.stop();
    if (wantAlarm && alarmLoaded_) alarm_.play();
    else if (!wantAlarm && infiltrationLoaded_) infiltration_.play();
}

void GameAudio::stopMusic() {
    infiltration_.stop();
    alarm_.stop();
    alarmPlaying_ = false;
}

void GameAudio::setEffectsVolume(float volume) {
    effectsVolume_ = std::clamp(volume, 0.f, 100.f);
    for (auto& voice : voices_) voice.setVolume(effectsVolume_);
}

void GameAudio::setMusicVolume(float volume) {
    musicVolume_ = std::clamp(volume, 0.f, 100.f);
    infiltration_.setVolume(musicVolume_);
    alarm_.setVolume(musicVolume_);
}

} // namespace shadow
