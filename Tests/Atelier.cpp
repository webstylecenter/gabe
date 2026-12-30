#include "../Source/Gale/Run.h"
#include "../Source/Gale/Atelier.h"
#include <cassert>
#include <fstream>
#include <iostream>
int main(){
    using namespace Gale;
    Course original=jungleCourse(),copy;
    std::ifstream file("Intermediate/Checks/Island.track");
    std::ostringstream data;data<<file.rdbuf();
    assert(atelier(data.str(),copy));
    assert(copy.passages.size()==4 && copy.profile.size()==original.profile.size());
    assert(copy.decks.size()==original.decks.size() && copy.boxes.size()==original.boxes.size());
    assert(copy.guards.size()==original.guards.size() && copy.trail.size()==original.trail.size());
    for(int x=0;x<copy.finish;++x)assert(std::abs(copy.ground(x)-original.ground(x))<.001);
    for(auto& d:original.decks) {
        auto same=[&](auto q){return q.left==d.left && q.right==d.right && q.type==d.type &&
          std::abs(d.height(d.left,42,0)-q.height(q.left,42,0))<.001 &&
          std::abs(d.height(d.right,42,0)-q.height(q.right,42,0))<.001;};
        assert(std::any_of(copy.decks.begin(),copy.decks.end(),same));
    }
    assert(!atelier("Atelier1 0 2048\nend",copy) && copy.jungle);
    std::ifstream test("Intermediate/Checks/Sandbox.track");
    std::ostringstream src;src<<test.rdbuf();
    Run r;
    assert(atelier(src.str(),copy));
    r.start(copy);
    for(int i=0;i<80;i++){
        r.patrol();
        assert(r.guard(0).x==120 && r.guard(0).z==16);
        assert(r.guard(1).x==280+(i+1)*2);
        auto p=r.guard(2);
        assert(p.x>=350 && p.x<=450 && std::abs(p.z-copy.ground(p.x)-16)<.1);
        assert(r.guard(3).z==200 && r.guard(3).x>=500 && r.guard(3).x<=600);
    }
    r.x=675;r.z=0;r.vx=6;
    for(int i=0;i<60;++i) r.move({1});
    assert(r.x<=696);
    r.restart();r.x=800;r.vx=6;
    for(int i=0;i<27;++i) r.move({1});
    assert(r.z>72 && r.vz>0);
    r.restart();r.x=1200;r.z=0;r.vx=7;
    for(int i=0;i<160&&!r.completed;++i)r.move({1});
    assert(r.completed);
    r.restart();r.x=1598;r.vx=6;r.move({1});
    assert(r.passageIndex==0);
    for(int i=0;i<160&&r.passageIndex>=0;++i)r.move({1});
    assert(r.passageIndex==-1 && r.x==1984);
    r.restart();r.x=2160;r.z=64;r.support=2;
    for(int i=0;i<60;++i)r.step({});
    assert(std::abs(r.x-2280)<.1 && std::abs(r.z-144)<.1);
    r.restart();r.x=copy.finish-1;r.vx=6;r.step({1});
    assert(r.won);
    std::ifstream layers("Intermediate/Checks/StudioTest.track");
    std::ostringstream buf;buf<<layers.rdbuf();
    assert(atelier(buf.str(),copy));
    assert(copy.caves.size()==1 && copy.decorations.size()==2);
    assert(copy.ground(1200)>49 && copy.ground(1600)<-49);
    assert(copy.decks.front().height(2200,0,0)==132);
    assert(copy.lane(400,0)==0 && copy.lane(400,-160)==-160);
    r.start(copy);r.x=400;r.z=-160;r.grounded=false;r.vz=12;
    for(int j=0;j<20;++j){r.step({});assert(r.z<=-94);}
    r.restart();r.x=400;r.z=0;r.vx=5;
    for(int j=0;j<10;++j){r.step({1});assert(r.z==0);}
    r.restart();r.x=40;r.vx=6;
    bool under=false;
    for(int j=0;j<240 && r.x<770;++j){
        r.step({1});
        if(r.x>340 && r.x<460 && r.z<-140)under=true;
    }
    assert(under && r.x>=770 && std::abs(r.z)<2);
    std::ifstream contours("Intermediate/Checks/ContourTest.track");
    std::ostringstream track;track<<contours.rdbuf();
    assert(atelier(track.str(),copy));
    assert(copy.ground(1199)==0 && copy.ground(1200)==96);
    assert(copy.lane(416,0)==0 && copy.lane(416,-192)==-192 && copy.lane(704,0)==-192);
    assert(copy.lane(1000,-200)==-212);
    assert(copy.decorations.front().mounted && copy.guards.front()==156 && copy.foes.front().z==107);
    assert(copy.decks.front().right-copy.decks.front().left==176);
    r.start(copy);r.x=704;
    for(int j=0;j<90;++j)r.step({});
    assert(r.z==-192);
    for(int j=0;j<200;++j)r.step({-1});
    assert(r.x>=120 && r.x<140 && r.z==-192);
    r.restart();r.x=40;r.step({});assert(r.vx>11 && r.vz==0);
    r.restart();r.x=320;r.step({});assert(r.vx<-8 && r.vz>8);
    r.restart();r.x=1196;r.vx=6;r.step({1});assert(r.x<1200 && r.z==0);
    r.restart();r.x=1900;r.z=96;r.step({});assert(!r.won && !r.poleReady());
    r.x=r.guardian().x;r.z=r.guardian().z-18;r.attack=true;r.updateGuardian();
    assert(r.guardianFall==1 && !r.poleReady());
    for(int j=0;j<44;++j)r.updateGuardian();
    assert(r.poleReady());
    r.x=1900;r.z=96;r.step({});assert(r.won);
    r.restart();assert(!r.poleReady());
    copy.goalMode=1;r.start(copy);r.x=copy.finish;r.z=96;r.step({});assert(!r.won);
    copy.goalMode=2;r.start(copy);r.x=1900;r.z=96;r.step({});assert(r.won);
    std::ifstream supports("Intermediate/Checks/Supports.track");
    std::ostringstream supportData;supportData<<supports.rdbuf();
    assert(atelier(supportData.str(),copy));
    assert(copy.decks[2].radius==-1 && copy.decks[3].radius==1);
    assert(copy.decks[4].depth()==96 && copy.decks[4].underside(280)==184);
    r.start(copy);r.trigger[2]=r.trigger[3]=0;r.ticks=59;assert(r.fallTime(2,544)<0 && r.fallTime(3,696)<0);r.ticks=60;
    assert(r.fallTime(2,448)<0 && r.fallTime(2,544)>=0);
    assert(r.fallTime(3,696)>=0 && r.fallTime(3,792)<0);
    std::ifstream devices("Intermediate/Checks/Devices.track");
    std::ostringstream deviceData;deviceData<<devices.rdbuf();
    assert(atelier(deviceData.str(),copy));
    assert(copy.forest() && !copy.jungle && !copy.scorched(9999));
    copy.environment=2;assert(copy.scorched(0) && !copy.jungle);
    copy.environment=1;
    r.start(copy);r.x=120;r.z=-320;assert(r.submerged());
    r.z=-425;assert(!r.submerged());r.z=-200;assert(!r.submerged());
    r.x=90;r.z=-320;assert(!r.submerged());
    assert(copy.decks.size()==10 && copy.fireBoss && copy.ceilingSpikes.size()==1);
    r.x=440;r.z=r.deckTop(2,440);r.support=2;r.grounded=true;
    double initial=r.z;r.step({});assert(r.z<initial && r.support==2);
    r.step({0,false,true,true});assert(!r.grounded && r.vz>0);
    for(int j=0;j<90 && !r.grounded;++j)r.step({0,false,true,false});
    assert(r.grounded && r.z>initial && r.support>=0);
    r.restart();r.x=440;r.z=r.deckTop(1,440);r.support=1;r.grounded=true;
    for(int j=0;j<600 && r.z<208;++j)r.step({0,false,true,r.grounded});
    assert(r.z>=208);
    r.restart();r.x=1000;r.z=-318;r.grounded=false;r.vz=4;r.rings=3;r.step({});
    assert(r.rings==0);
    r.restart();r.x=1400;for(int j=0;j<44;++j)r.updateGuardian();
    assert(r.shots.size()==3);
    std::cout<<"Gale Studio: pools, falling logs, ceiling spikes and Fire Breather OK\n";
    std::cout<<"Gale Studio: contour entry, vertical walls, branches, lift width, directional springs and boss reward OK\n";
    std::cout<<"Gale Studio: curves, scenery, upper lane, cave traversal and headroom OK\n";
    std::cout<<"Gale Studio: island round trip, patrols, wall, ramp, loop, tunnel, lift and goal OK\n";
}
