#include "WorldScene.hpp"
#include "renderer.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
class Menu : public Scene {
public:
    Menu(std::filesystem::path root, std::shared_ptr<Controls> settings, std::shared_ptr<shadow::GameAudio> audio)
        : root_(std::move(root)), settings_(std::move(settings)), audio_(std::move(audio)) {}
    void load() override {
        if(!font_.loadFromFile((root_/"shadow_assets/RobotoMono-Regular.ttf").string()))
            throw std::runtime_error("Missing game font. Rebuild to copy game resources.");
    }
    void handleEvent(const sf::Event& event) override {
        if(event.type==sf::Event::JoystickButtonPressed && !options_) {
            if(event.joystickButton.button==0) activate();
            if(event.joystickButton.button==1) Renderer::get_window().close();
            return;
        }
        if(event.type!=sf::Event::KeyPressed) return;
        auto k=event.key.code;
        if(binding_>=0) {
            if(k==sf::Keyboard::Escape){binding_=-1;return;}
            if(settings_->bind(static_cast<Controls::Action>(binding_),k)){binding_=-1;message_=settings_->save()?"Saved":"Could not save settings";}
            else message_="Key already assigned or reserved";
            return;
        }
        if(k==sf::Keyboard::Escape){if(options_){options_=false;selected_=0;}else Renderer::get_window().close();return;}
        const int count=options_?Controls::Count+6:4;
        if(k==sf::Keyboard::Up){selected_=(selected_+count-1)%count;if(audio_)audio_->play(shadow::sfx::menuMove);}
        if(k==sf::Keyboard::Down){selected_=(selected_+1)%count;if(audio_)audio_->play(shadow::sfx::menuMove);}
        if(k==sf::Keyboard::Enter)activate();
    }
    void update(const float& dt) override {
        if(options_)return;
        joystickTimer_-=dt;
        const float y=Controls::axis(sf::Joystick::Y);
        if(std::abs(y)>.5f&&joystickTimer_<=0){selected_=(selected_+(y>0?1:3))%4;joystickTimer_=.23f;if(audio_)audio_->play(shadow::sfx::menuMove);}
        if(std::abs(y)<.2f)joystickTimer_=0;
    }
    void render() override {
        auto& w=Renderer::get_window();w.setView(sf::View(sf::FloatRect(0,0,960,540)));
        sf::RectangleShape background({960,540});background.setFillColor(sf::Color(19,25,37));w.draw(background);
        auto text=[&](std::string value,float x,float y,unsigned size,sf::Color colour){sf::Text t(value,font_,size);t.setPosition(x,y);t.setFillColor(colour);w.draw(t);};
        text("SHADOW PROTOCOL",48,28,36,sf::Color(75,220,230));
        text(options_?"SETTINGS":"SELECT MISSION",50,88,20,sf::Color::White);
        if(!options_) {
            const std::array<std::string,4> labels{{"Loading Bay",settings_->serverUnlocked?"Server Wing":"Server Wing (complete Loading Bay first)","Settings","Quit"}};
            for(int i=0;i<4;++i)text((i==selected_?"> ":"  ")+labels[i],50,150+i*55,22,i==selected_?sf::Color(75,220,230):sf::Color::White);
            text("Arrow keys / stick: select   Enter / A: confirm",50,465,17,sf::Color(180,190,200));
            text("Esc: quit",50,491,17,sf::Color(180,190,200));
        } else {
            for(int i=0;i<Controls::Count+6;++i){
                std::string label;
                if(i<Controls::Count)label=std::string(Controls::names[i])+": "+Controls::keyName(settings_->keys[i]);
                else if(i==Controls::Count)label="Resolution: "+std::to_string(settings_->width)+" x "+std::to_string(settings_->height);
                else if(i==Controls::Count+1)label=settings_->fullscreen?"Mode: fullscreen":"Mode: windowed";
                else if(i==Controls::Count+2)label="Sound volume: "+std::to_string(int(settings_->effectsVolume));
                else if(i==Controls::Count+3)label="Music volume: "+std::to_string(int(settings_->musicVolume));
                else if(i==Controls::Count+4)label="Reset key bindings";
                else label="Back";
                text((i==selected_?"> ":"  ")+label,50,112+i*22,16,i==selected_?sf::Color(75,220,230):sf::Color::White);
            }
            text(binding_>=0?"Press a new key (Esc cancels)": "Enter: change selection / Esc: back",50,470,15,sf::Color(180,190,200));
            text(message_,50,496,14,sf::Color(240,180,95));
        }
    }
private:
    void activate() {
        if(audio_)audio_->play(shadow::sfx::menuSelect);
        if(options_) {
            if(selected_<Controls::Count){binding_=selected_;message_.clear();return;}
            if(selected_==Controls::Count){if(settings_->width==1920){settings_->width=1280;settings_->height=720;}else if(settings_->width==1280){settings_->width=960;settings_->height=540;}else{settings_->width=1920;settings_->height=1080;}applyWindow();}
            else if(selected_==Controls::Count+1){settings_->fullscreen=!settings_->fullscreen;applyWindow();}
            else if(selected_==Controls::Count+2){settings_->effectsVolume=settings_->effectsVolume>=100.f?0.f:settings_->effectsVolume+10.f;if(audio_)audio_->setEffectsVolume(settings_->effectsVolume);}
            else if(selected_==Controls::Count+3){settings_->musicVolume=settings_->musicVolume>=100.f?0.f:settings_->musicVolume+10.f;if(audio_)audio_->setMusicVolume(settings_->musicVolume);}
            else if(selected_==Controls::Count+4)settings_->keys=Controls::defaults;
            else {options_=false;selected_=2;}
            message_=settings_->save()?"Saved":"Could not save settings";return;
        }
        if(selected_==2){options_=true;selected_=0;return;}
        if(selected_==3){Renderer::get_window().close();return;}
        if(selected_==1&&!settings_->serverUnlocked)return;
        auto root=root_;auto settings=settings_;auto audio=audio_;
        auto scene=WorldScene::selectLevel(shadow::levels[selected_].id,root/"shadow_levels");
        scene->setAudio(audio);
        scene->configurePresentation(settings,root/"shadow_assets/RobotoMono-Regular.ttf",[root,settings,audio](){
            auto menu=std::make_shared<Menu>(root,settings,audio);menu->load();
            auto previous=GameSystem::get_active_scene();GameSystem::set_active_scene(menu);if(previous)previous->unload();
            Renderer::get_window().setTitle("Shadow Protocol");
        });
    }
    void applyWindow() {
        auto& w=Renderer::get_window();sf::VideoMode mode(settings_->width,settings_->height);
        if(settings_->fullscreen&&!mode.isValid()) {settings_->fullscreen=false;}
        w.create(mode,"Shadow Protocol",settings_->fullscreen?sf::Style::Fullscreen:sf::Style::Default);
        w.setFramerateLimit(60);
        w.setKeyRepeatEnabled(false);
    }
    std::filesystem::path root_; std::shared_ptr<Controls> settings_;std::shared_ptr<shadow::GameAudio> audio_;sf::Font font_;
    int selected_=0,binding_=-1;bool options_=false;float joystickTimer_=0;std::string message_;
};
}
int main(int argc,char** argv) {
    try {
        const auto root=std::filesystem::absolute(argv[0]).parent_path();
        auto settings=std::make_shared<Controls>();settings->load();
        auto audio=std::make_shared<shadow::GameAudio>();audio->load(root/"shadow_assets");
        audio->setEffectsVolume(settings->effectsVolume);audio->setMusicVolume(settings->musicVolume);
        if(argc>1) {
            std::shared_ptr<WorldScene> scene;
            if(const auto* level=shadow::findLevel(argv[1]))scene=WorldScene::selectLevel(level->id,root/"shadow_levels");
            else {scene=std::make_shared<WorldScene>(argv[1]);scene->load();GameSystem::set_active_scene(scene);}
            scene->setAudio(audio);
            scene->configurePresentation(settings,root/"shadow_assets/RobotoMono-Regular.ttf",[root,settings,audio](){auto menu=std::make_shared<Menu>(root,settings,audio);menu->load();auto previous=GameSystem::get_active_scene();GameSystem::set_active_scene(menu);if(previous)previous->unload();});
        } else {auto menu=std::make_shared<Menu>(root,settings,audio);menu->load();GameSystem::set_active_scene(menu);}
        if(settings->fullscreen&&!sf::VideoMode(settings->width,settings->height).isValid())settings->fullscreen=false;
        GameSystem::start(settings->width,settings->height,"Shadow Protocol",1.f/60.f,false,false,settings->fullscreen?sf::Style::Fullscreen:sf::Style::Default);
        return 0;
    } catch(const std::exception& error){std::cerr<<"Shadow Protocol: "<<error.what()<<'\n';return 1;}
}
