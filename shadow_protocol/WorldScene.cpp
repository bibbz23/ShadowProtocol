#include "WorldScene.hpp"
#include "renderer.hpp"
#include "Draw.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <iomanip>
#include <sstream>

namespace {
constexpr float stepTime = 1.f / 60.f;
constexpr float actorSize = 20.f;
constexpr float walkSpeed = 150.f;
constexpr float sprintSpeed = 240.f;
constexpr float crouchSpeed = 75.f;

using Key = sf::Keyboard;
shadow::Vec2 movement(const Controls& controls, float distance) {
    float x = float(controls.down(Controls::Right)) - float(controls.down(Controls::Left)) + Controls::axis(sf::Joystick::X);
    float y = float(controls.down(Controls::Down)) - float(controls.down(Controls::Up)) + Controls::axis(sf::Joystick::Y);
    float length = std::hypot(x,y);
    if (length > 1.f) { x /= length; y /= length; }
    return {x * distance, y * distance};
}
// levelInfo_ points into shadow::levels, so subtracting gives the index.
std::size_t missionIndex(const shadow::LevelInfo* info) {
    return info ? static_cast<std::size_t>(info - shadow::levels.data()) : 0;
}
sf::View worldView(const shadow::World& world, sf::Vector2u size) {
    sf::View view(sf::FloatRect(0.f, 0.f, world.width(), world.height()));
    const float aspect=world.width()/world.height();
    const float screen=static_cast<float>(std::max(1u,size.x))/std::max(1u,size.y);
    const float w=std::min(1.f,aspect*.80f/screen);
    const float h=std::min(.80f,screen/aspect);
    view.setViewport({(1.f-w)/2.f,(.80f-h)/2.f,w,h});
    return view;
}

void drawRing(sf::RenderWindow& window, shadow::Vec2 point, float radius, sf::Color colour) {
    sf::CircleShape ring(radius, 48);
    ring.setOrigin(radius, radius);
    ring.setPosition(point.x, point.y);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineColor(colour);
    ring.setOutlineThickness(1.4f);
    window.draw(ring);
}
}
WorldScene::WorldScene(std::filesystem::path levelPath,
                       std::optional<shadow::MissionRequirements> requirements,
                       shadow::EmitterSettings emitterSettings)
    : levelPath_(std::move(levelPath)), requirements_(requirements), feedback_(emitterSettings) {}

std::shared_ptr<WorldScene> WorldScene::selectLevel(std::string_view id,
                                                   const std::filesystem::path& levelsDirectory) {
    const auto* info = shadow::findLevel(id);
    if (!info) throw std::invalid_argument("Unknown mission: " + std::string(id));

    auto next = std::make_shared<WorldScene>(levelsDirectory / info->mapFile, info->requirements);
    next->levelInfo_ = info;
    next->load();
    auto previous = GameSystem::get_active_scene();
    if (previous) previous->unload();
    GameSystem::set_active_scene(next);
    return next;
}

void WorldScene::load() {
    mission_.emplace(shadow::World::load(levelPath_), requirements_);
    resetActors();
}

void WorldScene::resetActors() {
    player_ = shadow::centeredBody(world().playerSpawn(), actorSize, actorSize);
    playerMode_ = PlayerMode::Walk;
    guards_.clear();
    guardEntities_.list.clear();
    securityContext_.world = &world();
    securityContext_.player = player_;
    securityContext_.alarm = false;
    
    const auto& spawns = world().guardSpawns();
    const auto& patrols = world().patrols();
    for (std::size_t i = 0; i < spawns.size(); ++i) {
        shadow::Patrol patrol{{1,0}, {}}; // default: no route, facing right
        if (i < patrols.size()) patrol = patrols[i];
        guards_.push_back(makeGuardEntity(guardEntities_, spawns[i], patrol, (int)i, &securityContext_, &world()));
    }
    security_.reset(world());
    
    aimDirection_ = {1,0};
    accumulator_ = 0.f;
    feedback_.reset();
    interactionTime_ = 0.f;
    cooldownDenied_ = false;
    peakAlert_ = 0.f;
    scored_ = false;
    score_ = {};
}

void WorldScene::restartMission() {
    mission_.value().reset();
    resetActors();
    lastInteraction_ = shadow::InteractionResult::None;
    if (resetEnemies_) resetEnemies_();
}

void WorldScene::setMissionPaused(bool paused) {
    if (missionStatus().paused != paused) {
        mission_.value().setPaused(paused);
        accumulator_ = 0.f;
    }
}

std::vector<shadow::Rect> WorldScene::guardBodies() const {
    std::vector<shadow::Rect> bodies;
    for (const auto& guard: guards_) bodies.push_back(guard->guard().getBody());
    return bodies;
}

float WorldScene::alertLevel() const {
    float alert = security_.cameraAlert();
    for (const auto& guard : guards_) {
        if (guard->guard().getAwareness() > alert) alert = guard->guard().getAwareness();
    }
    return alert;
}

void WorldScene::reportPlayerCaught() { mission_.value().reportPlayerCaught(); }

void WorldScene::setEnemyResetCallback(std::function<void()> callback) {
    resetEnemies_ = std::move(callback);
}

void WorldScene::setNoiseCallback(std::function<void(const shadow::NoiseEvent&)> callback) {
    noiseCallback_ = std::move(callback);
}

void WorldScene::setAudio(std::shared_ptr<shadow::GameAudio> audio) {
    audio_ = std::move(audio);
}

void WorldScene::recordScore() {
    if (scored_) return;
    scored_ = true;
    score_ = shadow::scoreRun(missionStatus().elapsedSeconds, peakAlert_);
    if (!controls_) return;
    if (levelInfo_) {
        const auto mission = missionIndex(levelInfo_);
        if (mission < controls_->bestScores.size() && score_.total() > controls_->bestScores[mission])
            controls_->bestScores[mission] = score_.total();
    }
    // Also persists the unlock set by the caller.
    controls_->save();
}

void WorldScene::setFeedbackCallback(FeedbackCallback callback) {
    feedbackCallback_ = std::move(callback);
}

shadow::ThrowResult WorldScene::throwDistraction(shadow::Vec2 aim) {
    if (!mission_ || !mission_->isRunning()) return shadow::ThrowResult::Ignored;
    const auto result = feedback_.throwEmitter(shadow::center(player_), aim);
    if (result == shadow::ThrowResult::Ignored) return result;
    cooldownDenied_ = result == shadow::ThrowResult::OnCooldown;
    if (audio_ && !cooldownDenied_) audio_->play(shadow::sfx::throwEmitter);
    if (feedbackCallback_)
        feedbackCallback_(cooldownDenied_ ? FeedbackEvent::ThrowOnCooldown : FeedbackEvent::DistractionThrown, nullptr);
    return result;
}

void WorldScene::interact() {
    auto bodies = guardBodies();
    // A closing door must not overlap an emitter still in flight.
    if (const auto& projectile = feedback_.projectile()) bodies.push_back(*projectile);
    lastInteraction_ = mission_->interact(player_, bodies);
    interactionTime_ = 1.3f;
    if (audio_) {
        if (lastInteraction_ == shadow::InteractionResult::KeycardCollected ||
            lastInteraction_ == shadow::InteractionResult::DriveCollected)
            audio_->play(shadow::sfx::pickup);
        else if (lastInteraction_ == shadow::InteractionResult::KeycardRequired)
            audio_->play(shadow::sfx::locked);
    }
    if (!feedbackCallback_) return;
    switch (lastInteraction_) {
    case shadow::InteractionResult::KeycardCollected: feedbackCallback_(FeedbackEvent::KeycardCollected, nullptr); break;
    case shadow::InteractionResult::DriveCollected: feedbackCallback_(FeedbackEvent::DriveCollected, nullptr); break;
    case shadow::InteractionResult::KeycardRequired: feedbackCallback_(FeedbackEvent::KeycardRequired, nullptr); break;
    case shadow::InteractionResult::DoorOccupied: feedbackCallback_(FeedbackEvent::DoorOccupied, nullptr); break;
    default: break;
    }
}

void WorldScene::publishNoise() {
    for (const auto& event : feedback_.noiseEvents()) {
        if (event.id <= lastNoiseId_) continue;
        lastNoiseId_ = event.id;
        for (const auto& guard : guards_) guard->guard().hear(event);
        if (audio_) {
            switch (event.source) {
            case shadow::NoiseSource::Walking: audio_->play(shadow::sfx::footstep); break;
            case shadow::NoiseSource::Sprinting: audio_->play(shadow::sfx::sprint); break;
            case shadow::NoiseSource::Crouching: audio_->play(shadow::sfx::crouch); break;
            case shadow::NoiseSource::Distraction: audio_->play(shadow::sfx::distraction); break;
            }
        }
        if (noiseCallback_) noiseCallback_(event);
        if (feedbackCallback_) {
            feedbackCallback_(FeedbackEvent::NoiseGenerated, &event);
            if (event.source == shadow::NoiseSource::Distraction)
                feedbackCallback_(FeedbackEvent::DistractionLanded, &event);
        }
    }
}

void WorldScene::step(float dt) {
    const bool crouch = controls_->down(Controls::Crouch);
    const bool sprint = controls_->down(Controls::Sprint);
    float playerSpeed = walkSpeed;
    playerMode_ = PlayerMode::Walk;
    if (crouch) {
        playerSpeed = crouchSpeed;
        playerMode_ = PlayerMode::Crouch;
    } else if (sprint) {
        playerSpeed = sprintSpeed;
        playerMode_ = PlayerMode::Sprint;
    }
    const auto previous = shadow::center(player_);
    auto delta=movement(*controls_,playerSpeed*dt);
    if(std::hypot(delta.x,delta.y)>.01f) {const float length=std::hypot(delta.x,delta.y);aimDirection_={delta.x/length,delta.y/length};}
    player_ = world().move(player_, delta);
    feedback_.step(dt, world(), previous, shadow::center(player_), playerMode_);
    publishNoise();
    // Give guards this step's info, then update cameras and guards
    securityContext_.world = &world();
    securityContext_.player = player_;
    securityContext_.alarm = security_.updateCameras(dt, world(), player_);
    securityContext_.guardBodies = guardBodies();
    guardEntities_.update(dt);

    for (const auto& guard : guards_) {
        if (guard->caughtPlayer()) {
            reportPlayerCaught();
            break;
        }
    }
    peakAlert_ = std::max(peakAlert_, alertLevel());
}
void WorldScene::update(const float& dt) {
    auto& window = Renderer::get_window();
    if (!window.hasFocus()) {
        accumulator_ = 0.f;
        // A key already held on refocus must be released before it can trigger an action.
        interactHeld_ = resetHeld_ = pauseHeld_ = throwHeld_ = true;
        return;
    }
    if (audio_) audio_->updateMusic(alertLevel());
    const bool interactDown = controls_->down(Controls::Interact);
    const bool reset = controls_->down(Controls::Restart);
    const bool pause = controls_->down(Controls::Pause);
    const bool mouseThrow = sf::Mouse::isButtonPressed(sf::Mouse::Right);
    const bool throwDown = mouseThrow || controls_->down(Controls::Throw);
    const float aimX=Controls::axis(sf::Joystick::U), aimY=Controls::axis(sf::Joystick::R);
    const float aimLength=std::hypot(aimX,aimY);
    if(aimLength>.2f)aimDirection_={aimX/aimLength,aimY/aimLength};
    const bool interactPressed = interactDown && !interactHeld_;
    const bool resetPressed = reset && !resetHeld_;
    const bool pausePressed = pause && !pauseHeld_;
    interactHeld_ = interactDown;
    resetHeld_ = reset;
    const bool throwPressed = throwDown && !throwHeld_;
    pauseHeld_ = pause;
    throwHeld_ = throwDown;

    if (resetPressed) {
        restartMission();
        return;
    }
    if (pausePressed) {
        setMissionPaused(!missionStatus().paused);
        return;
    }
    auto& mission = mission_.value();
    if (!mission.isRunning()) return;
    feedback_.advanceCooldown(dt);
    interactionTime_ = std::max(0.f, interactionTime_ - dt);
    if (interactPressed) interact();
    if (throwPressed) {
        if(mouseThrow || Key::isKeyPressed(controls_->keys[Controls::Throw])) {
            const auto aim = window.mapPixelToCoords(sf::Mouse::getPosition(window), worldView(world(),window.getSize()));
            throwDistraction({aim.x, aim.y});
        } else { auto p=shadow::center(player_);throwDistraction({p.x+aimDirection_.x*220.f,p.y+aimDirection_.y*220.f}); }
    }
    // The mission clock counts active frame time, including time dropped by the simulation cap.
    mission.advanceTime(dt);
    // Lab 9 supplies elapsed time; keep collision simulation on a fixed step.
    accumulator_ += std::clamp(dt, 0.f, 0.25f);
    while (accumulator_ >= stepTime && mission.isRunning()) {
        step(stepTime);
        accumulator_ -= stepTime;
        mission.checkExtraction(player_);
        if(mission.status().outcome==shadow::MissionOutcome::Completed) {
            if(levelInfo_==&shadow::levels.front() && !controls_->serverUnlocked) controls_->serverUnlocked=true;
            recordScore();
        }
    }
    // Stop this frame as well if an enemy entity reports a catch during its update.
    for (const auto& entity : get_entities()) {
        if (!mission.isRunning()) break;
        entity->update(dt);
    }
}

void WorldScene::configurePresentation(std::shared_ptr<Controls> controls,const std::filesystem::path& fontPath,std::function<void()> returnToMenu) {
    controls_=std::move(controls); fontLoaded_=font_.loadFromFile(fontPath.string());
    if(!fontLoaded_) throw std::runtime_error("Missing HUD font: "+fontPath.string());
    returnToMenu_=std::move(returnToMenu);
}
void WorldScene::handleEvent(const sf::Event& event) {
    if(((event.type==sf::Event::KeyPressed && event.key.code==Key::Escape) || (event.type==sf::Event::JoystickButtonPressed && event.joystickButton.button==1)) && returnToMenu_) {
        auto callback=returnToMenu_;callback();
    }
}
void WorldScene::updateWindowTitle(sf::RenderWindow& window) {
    const std::string title=levelInfo_?std::string("Shadow Protocol - ")+levelInfo_->name:"Shadow Protocol";
    if(title!=windowTitle_){window.setTitle(title);windowTitle_=title;}
}
void WorldScene::drawHud(sf::RenderWindow& window) {
    if(!fontLoaded_) return;
    window.setView(sf::View(sf::FloatRect(0,0,960,540)));
    const auto status=missionStatus();
    drawRect(window,{0,432,960,108},sf::Color(15,20,30));
    auto line=[&](std::string value,float x,float y,unsigned size=16,sf::Color colour=sf::Color::White){sf::Text text(value,font_,size);text.setPosition(x,y);text.setFillColor(colour);window.draw(text);};
    std::string objective="Reach extraction";
    if(status.objective==shadow::MissionObjective::CollectKeycard)objective="Collect the keycard";
    if(status.objective==shadow::MissionObjective::CollectDrive)objective="Collect the encrypted drive";
    if(status.outcome==shadow::MissionOutcome::Completed)objective="MISSION COMPLETE - restart or return to menu";
    if(status.outcome==shadow::MissionOutcome::Failed)objective="PLAYER CAUGHT - restart or return to menu";
    if(status.paused)objective="PAUSED - pause action to continue";
    line(objective,16,442,19,sf::Color(110,230,235));
    std::ostringstream info;
    if(status.outcome==shadow::MissionOutcome::Completed) {
        const auto mission=missionIndex(levelInfo_);
        info<<"Score "<<score_.total()<<"   Finish "<<score_.base<<"   Speed "<<score_.speed<<"   Stealth "<<score_.stealth;
        if(controls_ && mission<controls_->bestScores.size()) info<<"   Best "<<controls_->bestScores[mission];
    } else {
        info<<"Time "<<std::fixed<<std::setprecision(1)<<status.elapsedSeconds<<"s   Keycard "<<(status.hasKeycard?"YES":"NO")<<"   Drive "<<(status.hasDrive?"YES":"NO")<<"   Emitter "<<std::ceil(feedback_.cooldownRemaining())<<"s";
    }
    line(info.str(),16,469);
    std::string message;
    if(interactionTime_>0){using I=shadow::InteractionResult;switch(lastInteraction_){case I::KeycardCollected:message="Keycard collected";break;case I::DriveCollected:message="Drive collected";break;case I::KeycardRequired:message="Locked door: keycard required";break;case I::DoorOccupied:message="Doorway occupied";break;default:break;}}
    if(cooldownDenied_ && feedback_.cooldownRemaining()>0 && message.empty())message="Emitter recharging";
    if(message.empty())message="Move: "+Controls::keyName(controls_->keys[Controls::Up])+"/"+Controls::keyName(controls_->keys[Controls::Left])+"/"+Controls::keyName(controls_->keys[Controls::Down])+"/"+Controls::keyName(controls_->keys[Controls::Right])+" | Interact: "+Controls::keyName(controls_->keys[Controls::Interact])+" | RMB throw | Esc menu";
    line(message,16,506,14);
    line("Alert",770,469,15);drawRect(window,{770,492,170,8},sf::Color(55,55,65));drawRect(window,{770,492,170*alertLevel(),8},sf::Color(240,105,65));
}
void WorldScene::render() {
    auto& window = Renderer::get_window();
    updateWindowTitle(window);
    // Use the engine's window; preserve the logical level coordinates at any test window size.
    window.setView(worldView(world(),window.getSize()));
    drawRect(window, {0, 0, world().width(), world().height()}, sf::Color(24, 29, 38));
    if (const auto& zone = world().extractionZone())
        drawRect(window, *zone, missionStatus().extractionAvailable
            ? sf::Color(70, 200, 95) : sf::Color(65, 85, 65));
    for (const auto& event : feedback_.noiseEvents()) {
        const bool distraction = event.source == shadow::NoiseSource::Distraction;
        const auto alpha = static_cast<sf::Uint8>(std::min(1.f, event.remainingSeconds / 0.2f) *
                                                 (distraction ? 200.f : 90.f));
        drawRing(window, event.position, event.radius,
                 distraction ? sf::Color(235, 90, 210, alpha) : sf::Color(100, 205, 235, alpha));
        if (distraction) drawRect(window, shadow::centeredBody(event.position, 8.f, 8.f), sf::Color(235, 90, 210));
    }
    for (const auto& object : world().obstacles()) {
        sf::Color colour(85, 94, 110);
        if (object.kind == shadow::Kind::Crate) colour = sf::Color(145, 94, 50);
        if (object.kind == shadow::Kind::Cabinet) colour = sf::Color(49, 67, 98);
        if (object.kind == shadow::Kind::Door) colour = object.open ? sf::Color(50, 110, 70) : sf::Color(240, 180, 55);
        if (object.locked) colour = sf::Color(170, 75, 105);
        drawRect(window, object.bounds, colour);
        if (object.kind == shadow::Kind::Cabinet)
            drawRect(window, {object.bounds.x + 5.f, object.bounds.y + 5.f, 8.f, 2.f}, sf::Color(91, 155, 209));
    }
    if (levelInfo_ == &shadow::levels.front()) {
        for (const auto& patrol : world().patrols())
            for (const auto waypoint : patrol.waypoints)
                drawRect(window, shadow::centeredBody(waypoint, 5.f, 5.f), sf::Color(96, 64, 98));
    }
    for (std::size_t i=0;i<world().cameras().size();++i) {
        const auto& camera=world().cameras()[i];const auto& ai=security_.cameras()[i];
        drawCone(window,world(),camera.position,ai.facing,shadow::CAMERA_VIEW_RANGE,shadow::CAMERA_VIEW_ANGLE,sf::Color(220,100,170,45));
        drawRect(window, shadow::centeredBody(camera.position, 12.f, 12.f), sf::Color(179, 86, 148));
        const shadow::Vec2 tip{camera.position.x + 8.f * ai.facing.x,
                               camera.position.y + 8.f * ai.facing.y};
        drawRect(window, shadow::centeredBody(tip, 5.f, 5.f), sf::Color(229, 151, 198));
    }
    for (const auto& pickup : mission_.value().remainingPickups())
        drawRect(window, pickup.bounds, pickup.kind == shadow::PickupKind::Keycard
            ? sf::Color(250, 210, 80) : sf::Color(175, 110, 235));
    guardEntities_.render();
    sf::Color playerColour(45, 210, 220);
    if (playerMode_ == PlayerMode::Crouch) playerColour = sf::Color(60, 130, 180);
    if (playerMode_ == PlayerMode::Sprint) playerColour = sf::Color(120, 245, 255);
    drawRect(window, player_, playerColour);
    if (interactionTime_ > 0.f) {
        const auto alpha = static_cast<sf::Uint8>(std::min(1.f, interactionTime_ / 0.4f) * 200.f);
        if (lastInteraction_ == shadow::InteractionResult::KeycardCollected)
            drawRing(window, shadow::center(player_), 16.f, sf::Color(250, 210, 80, alpha));
        if (lastInteraction_ == shadow::InteractionResult::DriveCollected)
            drawRing(window, shadow::center(player_), 16.f, sf::Color(175, 110, 235, alpha));
    }
    if (const auto& projectile = feedback_.projectile())
        drawRect(window, *projectile, sf::Color(238, 125, 220));
    Scene::render();
    Renderer::render(); // Draw queued world entities before switching to HUD coordinates.
    drawHud(window);
}
void WorldScene::unload() {
    if (audio_) audio_->stopMusic();
    audio_.reset();
    guards_.clear();
    guardEntities_.list.clear();
    mission_.reset();
    resetEnemies_ = {};
    feedback_.reset();
    noiseCallback_ = {};
    feedbackCallback_ = {};
    windowTitle_.clear();
    lastInteraction_ = shadow::InteractionResult::None;
    Scene::unload();
}
