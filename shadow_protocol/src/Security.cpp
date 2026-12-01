#include "shadow/Security.hpp"
#include <algorithm>
#include <cmath>
#include <queue>
namespace shadow {
namespace {
float distance(Vec2 a, Vec2 b) { return std::hypot(a.x-b.x,a.y-b.y); }
Vec2 direction(Vec2 a, Vec2 b) { float d=distance(a,b); return d>0 ? Vec2{(b.x-a.x)/d,(b.y-a.y)/d} : Vec2{}; }
// Route through free tile centres; closed doors and props count as blocked.
std::vector<Vec2> route(const World& w, Rect body, Vec2 target) {
    const float tile=w.tileSize(); const int cols=int(w.width()/tile), rows=int(w.height()/tile);
    const auto start=center(body);
    if(distance(w.clipTravel(body,target),target)<.02f && !w.blocked(centeredBody(target,body.w,body.h))) return {target};
    auto index=[&](Vec2 p){ return std::clamp(int(p.y/tile),0,rows-1)*cols+std::clamp(int(p.x/tile),0,cols-1); };
    auto point=[&](int i){ return Vec2{(i%cols+.5f)*tile,(i/cols+.5f)*tile}; };
    const int from=index(start), goal=index(target);
    std::vector<int> parent(cols*rows,-1); std::queue<int> open; open.push(from); parent[from]=from;
    int best=from;
    while(!open.empty()) {
        int i=open.front(); open.pop();
        if(distance(point(i),target)<distance(point(best),target)) best=i;
        if(i==goal) {best=i; break;}
        const int x=i%cols,y=i/cols;
        for(auto d: {Vec2{1,0},Vec2{-1,0},Vec2{0,1},Vec2{0,-1}}) {
            const int nx=x+int(d.x),ny=y+int(d.y);
            if(nx<0||nx>=cols||ny<0||ny>=rows) continue;
            const int j=ny*cols+nx;
            if(parent[j]!=-1 || w.blocked(centeredBody(point(j),body.w,body.h))) continue;
            parent[j]=i; open.push(j);
        }
    }
    std::vector<Vec2> result;
    for(int i=best;i!=from;i=parent[i]) result.push_back(point(i));
    // Align to the current tile before following perpendicular corridors.
    result.push_back(point(from)); std::reverse(result.begin(),result.end());
    if(best==goal && !w.blocked(centeredBody(target,body.w,body.h))) result.push_back(target);
    return result;
}
void target(GuardAI& g, GuardState state, Vec2 p) { if(g.state!=state || distance(g.target,p)>20.f) g.replan=0; g.state=state; g.target=p; if(state==GuardState::Investigate)g.searchTime=6.f; }
}
bool visible(const World& w, Vec2 origin, Vec2 facing, Vec2 target, float range,float angle) {
    const float d=distance(origin,target); if(d>range) return false;
    const auto dir=direction(origin,target);
    return (d<1.f || dir.x*facing.x+dir.y*facing.y>=std::cos(angle)) && w.clearSight(origin,target);
}
void Security::reset(const World& w) {
    elapsed_=0; guards_.assign(w.guardSpawns().size(),{}); cameras_.assign(w.cameras().size(),{});
    for(std::size_t i=0;i<guards_.size();++i) {
        if(i<w.patrols().size()) guards_[i].facing=w.patrols()[i].facing;
        guards_[i].target=w.guardSpawns()[i];
    }
    for(std::size_t i=0;i<cameras_.size();++i) cameras_[i].facing=w.cameras()[i].facing;
}
void Security::hear(const NoiseEvent& e,const std::vector<Rect>& bodies) {
    for(std::size_t i=0;i<guards_.size()&&i<bodies.size();++i)
        if(guards_[i].state!=GuardState::Chase && canHear(e,center(bodies[i])))
            target(guards_[i],GuardState::Investigate,e.position);
}
bool Security::update(float dt,const World& w,Rect player,std::vector<Rect>& bodies) {
    elapsed_+=dt; const Vec2 p=center(player);
    bool alarm=false;
    for(std::size_t i=0;i<cameras_.size();++i) {
        auto& c=cameras_[i]; const auto& placement=w.cameras()[i];
        float angle=std::atan2(placement.facing.y,placement.facing.x)+.75f*std::sin(elapsed_*.9f);
        c.facing={std::cos(angle),std::sin(angle)};
        bool sees=visible(w,placement.position,c.facing,p,190.f,.52f);
        c.awareness=std::clamp(c.awareness+(sees?dt*.9f:-dt*.65f),0.f,1.f);
        alarm |= sees && c.awareness>=1.f;
    }
    for(std::size_t i=0;i<guards_.size()&&i<bodies.size();++i) {
        auto& g=guards_[i]; auto& body=bodies[i]; auto pos=center(body);
        bool sees=visible(w,pos,g.facing,p,155.f,.65f);
        g.awareness=std::clamp(g.awareness+(sees?dt*1.6f:-dt*.65f),0.f,1.f);
        if(overlaps(body,player)) return true;
        if(alarm || (sees && (g.awareness>=1.f || g.state==GuardState::Chase))) target(g,GuardState::Chase,p);
        else if(g.state==GuardState::Chase && !sees) {g.state=GuardState::Search;g.searchTime=3.f;}
        if(g.state==GuardState::Patrol) {
            if(i<w.patrols().size() && !w.patrols()[i].waypoints.empty()) {
                const auto& waypoints=w.patrols()[i].waypoints;
                if(distance(pos,waypoints[g.waypoint])<3.f) {g.waypoint=(g.waypoint+1)%waypoints.size();g.replan=0;}
                target(g,GuardState::Patrol,waypoints[g.waypoint]);
            }
        } else if(g.state==GuardState::Investigate) {g.searchTime-=dt;if(distance(pos,g.target)<4.f||g.searchTime<=0){g.state=GuardState::Search;g.searchTime=2.f;}}
        if(g.state==GuardState::Search) {g.searchTime-=dt;if(g.searchTime<=0){g.state=GuardState::Patrol;g.replan=0;}}
        g.replan-=dt;
        if(g.replan<=0) {g.path=route(w,body,g.target);g.replan=.6f;}
        while(!g.path.empty() && distance(pos,g.path.front())<2.f) g.path.erase(g.path.begin());
        if(!g.path.empty()) {
            const auto dir=direction(pos,g.path.front());
            const float speed=g.state==GuardState::Chase?125.f:65.f;
            const float amount=std::min(speed*dt,distance(pos,g.path.front()));
            auto next=w.move(body,{dir.x*amount,dir.y*amount});
            if(distance(center(next),pos)>.001f) g.facing=dir;
            body=next;
        }
        if(overlaps(body,player)) return true;
    }
    return false;
}
float Security::alert() const { float a=0; for(auto& g:guards_) a=std::max(a,g.awareness);for(auto& c:cameras_) a=std::max(a,c.awareness);return a; }
} // namespace shadow
