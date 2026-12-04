#pragma once
#include "shadow/Levels.hpp"
#include <SFML/Graphics.hpp>
#include <array>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <string>

struct Controls {
    enum Action { Left, Right, Up, Down, Sprint, Crouch, Interact, Restart, Pause, Throw, Count };
    inline static constexpr std::array<sf::Keyboard::Key, Count> defaults{{sf::Keyboard::A,sf::Keyboard::D,sf::Keyboard::W,sf::Keyboard::S,sf::Keyboard::LShift,sf::Keyboard::C,sf::Keyboard::E,sf::Keyboard::R,sf::Keyboard::P,sf::Keyboard::F}};
    inline static constexpr std::array<const char*,Count> names{{"Left","Right","Up","Down","Sprint","Crouch","Interact","Restart","Pause","Throw"}};
    std::array<sf::Keyboard::Key, Count> keys=defaults;
    unsigned width=1920,height=1080;
    bool fullscreen=false;
    bool serverUnlocked=false;
    float effectsVolume=70.f,musicVolume=50.f;
    std::array<int,shadow::levels.size()> bestScores{};
    static std::filesystem::path file() {
#ifdef _WIN32
        const char* base=std::getenv("APPDATA");
#else
        const char* base=std::getenv("HOME");
#endif
        return (base ? std::filesystem::path(base) : std::filesystem::current_path()) / "ShadowProtocol" / "settings.txt";
    }
    bool bind(Action action, sf::Keyboard::Key key) {
        if(key<0 || key>=sf::Keyboard::KeyCount || key==sf::Keyboard::Escape) return false;
        for(unsigned i=0;i<Count;++i) if(i!=unsigned(action) && keys[i]==key) return false;
        keys[action]=key; return true;
    }
    void load() {
        std::ifstream in(file()); unsigned w,h;bool full,unlocked;
        if(!(in>>w>>h>>full>>unlocked)) return;
        if((w==1920&&h==1080)||(w==1280&&h==720)||(w==960&&h==540)){width=w;height=h;fullscreen=full;}
        serverUnlocked=unlocked;
        auto candidate=defaults;
        for(auto& k:candidate){int n;if(!(in>>n)||n<0||n>=sf::Keyboard::KeyCount||n==sf::Keyboard::Escape)return;k=static_cast<sf::Keyboard::Key>(n);}
        for(unsigned i=0;i<Count;++i)for(unsigned j=i+1;j<Count;++j)if(candidate[i]==candidate[j])return;
        keys=candidate;
        // Written after the keys so older settings files still load.
        float effects,music;
        if(in>>effects>>music){effectsVolume=std::clamp(effects,0.f,100.f);musicVolume=std::clamp(music,0.f,100.f);}
        for(auto& best:bestScores){int value;if(!(in>>value)||value<0)return;best=value;}
    }
    bool save() const {
        std::error_code ec; std::filesystem::create_directories(file().parent_path(),ec); if(ec)return false;
        std::ofstream out(file());out<<width<<' '<<height<<' '<<fullscreen<<' '<<serverUnlocked<<'\n';
        for(auto key:keys)out<<int(key)<<' ';out<<'\n';
        out<<effectsVolume<<' '<<musicVolume<<'\n';
        for(int best:bestScores)out<<best<<' ';out<<'\n';return bool(out);
    }
    bool down(Action a) const {
        if(sf::Keyboard::isKeyPressed(keys[a]))return true;
        if(!sf::Joystick::isConnected(0))return false;
        switch(a){case Sprint:return sf::Joystick::isButtonPressed(0,5);case Crouch:return sf::Joystick::isButtonPressed(0,4);case Interact:return sf::Joystick::isButtonPressed(0,0);case Restart:return sf::Joystick::isButtonPressed(0,3);case Pause:return sf::Joystick::isButtonPressed(0,7);case Throw:return sf::Joystick::isButtonPressed(0,2);default:return false;}
    }
    static float axis(sf::Joystick::Axis a) {
        if(!sf::Joystick::isConnected(0)||!sf::Joystick::hasAxis(0,a))return 0;
        const float v=sf::Joystick::getAxisPosition(0,a)/100.f;
        return std::abs(v)<.2f?0.f:v;
    }
    static std::string keyName(sf::Keyboard::Key k) {
        if(k>=sf::Keyboard::A&&k<=sf::Keyboard::Z)return std::string(1,char('A'+k-sf::Keyboard::A));
        if(k>=sf::Keyboard::Num0&&k<=sf::Keyboard::Num9)return std::string(1,char('0'+k-sf::Keyboard::Num0));
        switch(k){case sf::Keyboard::LShift:return "Left Shift";case sf::Keyboard::RShift:return "Right Shift";case sf::Keyboard::LControl:return "Left Ctrl";case sf::Keyboard::RControl:return "Right Ctrl";case sf::Keyboard::Space:return "Space";case sf::Keyboard::Tab:return "Tab";case sf::Keyboard::Left:return "Left arrow";case sf::Keyboard::Right:return "Right arrow";case sf::Keyboard::Up:return "Up arrow";case sf::Keyboard::Down:return "Down arrow";default:return "Key "+std::to_string(int(k));}
    }
};
