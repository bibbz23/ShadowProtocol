#include "shadow/Security.hpp"
#include "shadow/Levels.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace shadow;
static void check(bool c,const char* message){if(!c)throw std::runtime_error(message);}
static float distance(Vec2 a,Vec2 b){return std::hypot(a.x-b.x,a.y-b.y);}
int main(int argc,char** argv){
    try {
        check(argc==2,"level directory required");
        for(const auto& level:levels){
            auto w=World::load(std::filesystem::path(argv[1])/level.mapFile);
            Security ai;ai.reset(w);std::vector<Rect> guards;
            for(auto p:w.guardSpawns())guards.push_back(centeredBody(p,20,20));
            const auto player=centeredBody(w.playerSpawn(),20,20);
            check(ai.guards().size()==guards.size(),"guard count");
            check(ai.cameras().size()==w.cameras().size(),"camera count");
            check(!visible(w,center(guards[0]),ai.guards()[0].facing,center(player),155,.65f),"spawn hidden");
            bool moved=false;auto original=center(guards[0]);
            auto cameraFacing=ai.cameras().empty()?Vec2{}:ai.cameras()[0].facing;
            for(int i=0;i<600;++i){
                ai.update(1.f/60,w,player,guards);
                for(auto body:guards)check(!w.blocked(body),"patrol entered obstacle");
                moved|=distance(center(guards[0]),original)>32;
            }
            check(moved,"autonomous patrol did not move");
            if(!ai.cameras().empty())check(distance(cameraFacing,ai.cameras()[0].facing)>.02f,"camera does not rotate");
            ai.reset(w); guards.clear();for(auto p:w.guardSpawns())guards.push_back(centeredBody(p,20,20));
            auto pos=center(guards[0]); ai.hear({1,pos,100,NoiseSource::Distraction,1},guards);
            check(ai.guards()[0].state==GuardState::Investigate,"guard does not hear noise");
            check(ai.update(1.f/60,w,guards[0],guards),"contact should catch player");
            ai.reset(w);check(ai.alert()==0 && ai.guards()[0].state==GuardState::Patrol,"reset security");
            std::cout<<level.name<<" security checks passed\n";
        }
        auto w=World::load(std::filesystem::path(argv[1])/levels[0].mapFile);
        auto pos=w.guardSpawns()[0];
        check(visible(w,pos,{1,0},{pos.x+32,pos.y},155,.65f),"clear forward sight");
        check(!visible(w,pos,{-1,0},{pos.x+32,pos.y},155,.65f),"behind guard");
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
