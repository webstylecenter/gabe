#include "../Source/Gale/Run.h"
#include "../Source/Gale/Atelier.h"
#include "../Source/Gale/Series.h"
#include <cassert>
#include <fstream>
#include <iostream>
int main(){
    using namespace Gale;
    {
        std::ifstream input("Intermediate/Checks/Marble.track");
        std::ostringstream data;data<<input.rdbuf();
        Course zone;
        assert(atelier(data.str(),zone) && zone.marble());
        Run game;game.start(zone);
        // Replay with normal acceleration, no teleporting or immunity.
        int nextJump=0, jumps[]={340,508,680,4010},hold=0;
        bool pressed=false,chased=false;
        for(int tick=0;tick<1500 && !game.won;++tick){
            bool jump=nextJump<4 && game.grounded && game.x>=jumps[nextJump];
            if(jump){++nextJump;hold=40;}
            game.step({1,false,hold-->0,jump});
            assert(!game.stun && game.lives==3);
            for(auto& f:game.map.forge){
                if(f.kind==ForgeKind::Plate && f.active)pressed=true;
                if(f.kind==ForgeKind::Surge && f.active && f.pos>f.x+128)chased=true;
            }
        }
        assert(pressed && chased && game.won);
        game.restart();
        for(auto& f:game.map.forge){
            assert(!f.active && f.pos==f.x);
            if(f.kind==ForgeKind::Disc && !f.setting){
                game.x=f.x+f.w/2;game.z=f.y;game.support=f.deck;game.grounded=true;
                double last=f.y,largestDrop=0;
                for(int i=0;i<240;++i){
                    game.step({});
                    assert(game.support==f.deck && game.z==f.top && game.lives==3);
                    largestDrop=std::max(largestDrop,last-game.z);last=game.z;
                }
                assert(largestDrop>8);
                game.support=-1;game.z=f.top-46;assert(game.forgeHit(game.z+38));
                break;
            }
        }
        game.restart();
        // Push from the right, with no switch contact. The locked press stays down.
        game.x=1537;game.z=0;game.grounded=true;
        for(int i=0;i<42;++i)game.step({-1});
        for(auto& f:game.map.forge){
            if(f.kind==ForgeKind::Cube)assert(f.pos<f.x-20);
            if(f.kind==ForgeKind::Disc && f.setting)assert(f.top==f.y);
            if(f.kind==ForgeKind::Jet){
                assert(f.active && f.top>f.y);
                game.x=f.x+f.w*.5;game.z=f.top;
                assert(game.forgeHit(game.z+38));
            }
        }
        game.restart();
        game.x=3468;game.z=0;game.step({});
        for(int i=0;i<50 && game.lives==3;++i)game.step({});
        assert(game.lives==2 && game.x==zone.spawn.x);
        for(auto& f:game.map.forge)assert(!f.active && f.pos==f.x);
        std::cout<<"Marble Vale: full run, puzzle, press, lava chase and reset OK\n";
    }
    {
        std::ifstream input("Intermediate/Checks/MZ1.track");
        std::ostringstream data;data<<input.rdbuf();
        Course zone;
        assert(atelier(data.str(),zone) && zone.marble() && zone.trail.size()==62);
        Run game;game.start(zone);
        // Lava is a one-way floor. Recover from the impulse, walk during
        // immunity and lose a life on the next contact without rings.
        game.x=3370;game.z=-810;game.vz=-6;game.grounded=false;game.rings=8;
        for(int i=0;i<10 && !game.stun;++i) game.step({});
        assert(game.stun && !game.rings && game.vz>0 && game.z==-832);
        for(int i=0;i<70;++i){
            game.step({});
            assert(game.z>=-832 && game.lives==3);
        }
        assert(game.grounded && game.z==-832);
        double startX=game.x;
        for(int i=0;i<24;++i)game.step({1});
        assert(game.x>startX && game.z==-832);
        game.rings=0;game.shield=0;game.step({});
        assert(game.lives==2);
        game.restart();
        assert(zone.foes[0].kind==Kind::Caterpillar && zone.foes[8].kind==Kind::Bat);
        game.x=2610;game.z=-352;
        bool dives=false,flies=false,returns=false;
        for(int n=1;n<360;++n){
            game.ticks=n;game.stepForge({});game.patrol();
            auto& bat=game.patrols[8];
            dives|=bat.steps==1;flies|=bat.steps==2;
            returns|=flies && bat.steps==0 && bat.z==-240;
            auto& worm=game.patrols[0];
            bool floor=false;
            for(size_t j=0;j<game.map.decks.size();++j){
                auto& d=game.map.decks[j];
                if(worm.x>=d.left && worm.x<=d.right && std::abs(game.deckTop(j,worm.x)+9-worm.z)<.01) floor=true;
            }
            assert(worm.active && floor);
        }
        assert(dives && flies && returns);
        auto& worm=game.patrols[3];
        game.attack=true;game.z=worm.z;game.x=worm.x;
        assert(game.wormSpikes(3));
        game.x+=worm.direction*21;
        assert(!game.wormSpikes(3) && game.hitsFoe(3));
        game.restart();
        // R/L run to an X coordinate. Lowercase commands last a fixed number
        // of frames. J sets jump duration for the next command.
        std::istringstream route(
            "R455 J42 R762 J42 R923 J42 r65 J42 R1270 J42 R1368 l23 r97 J42 R1600 J42 R1830 J42 "
            "R2620 J42 R2870 J42 R3080 J42 R3330 J42 r138 "
            "l154 J4 l63 J4 l63 J4 l63 J1 l70 J5 l70 J17 l50 J2 l52 r189 w22 J2 w78 l65 r120 L2640 w477 "
            "R3015 r15 l14 w286 r11 J40 r70 w40 J5 R4035 J35 r21 l14 w180 r96 "
            "J38 w220 J35 l64 J38 l33 w112 r51 l5 w10 J40 w93 r17 J7 R4252 J20 r63 "
            "J32 r57 J40 R4689 J40 r102 J40 R5270 J40 R5530 J40 r280");
        char cmd;
        int n,hold=0;
        bool plate=false;
        while(!game.won && route>>cmd>>n){
            if(cmd=='J'){hold=n;continue;}
            int dir=cmd=='w'?0:cmd=='L'||cmd=='l'?-1:1;
            bool target=cmd=='R'||cmd=='L';
            for(int i=0;i<(target?800:n) && !game.won;++i){
                game.step({dir,false,hold>0,hold>0 && i==0});
                if(hold>0)--hold;
                assert(game.lives==3 && !game.stun);
                for(const auto& f:game.map.forge)
                    if(f.kind==ForgeKind::Plate && f.active)plate=true;
                if(target && dir*(game.x-n)>=0)break;
            }
        }
        assert(plate && game.respawn==2688 && game.won);
        std::cout<<"S1E3 Marble Zone: complete Act 1 replay OK\n";
    }
    Series series;
    assert(series.read("b\na_1 play\nb_1 play\nc_1 draft\nd_1 play\n"));
    assert(series.index(series.selected)==1 && series.next(false,0)==0);
    series.current="a";
    assert(series.next(false,0)==1);
    series.current="b";
    assert(series.next(true,22)==3);
    series.current="d";
    assert(series.next(false,0)==0);
    for(unsigned n=0;n<60;++n){
        std::vector<std::string> round;
        for(int i=0;i<3;++i){
            round.push_back(series.current);
            int next=series.next(true,n+i);
            assert(next>=0 && next!=2 && series.levels[next].id!=series.current);
            series.current=series.levels[next].id;
        }
        assert(round[0]!=round[1] && round[1]!=round[2] && round[0]!=round[2]);
    }
    series.current="b";
    assert(series.read("b\nd_2 play\nb_3 play\na_1 play\n") && series.next(false,0)==2);
    assert(!series.read("bad\n../bad_1 play\n"));
    assert(series.read("a\na_1 play\n"));
    series.current="a";
    assert(series.next(true,1)==-1 && series.next(false,1)==0);
    // A previous publication used the same grip coordinates for every model.
    Course rooted;
    assert(atelier("Atelier1 0 1200\nground 0 0 0 0 0 0 0 0\nground 1200 0 0 0 0 0 0 0\n"
        "block 100 120 200 40 14 14 31 0\ndecor 200 147 100 200 2 -1 1 3\n"
        "bot 228 254 96 0 8 0 1 -1\ndecor 200 5 100 200 2 -1 0 2\nend",rooted));
    auto& palm=rooted.decorations[0];
    assert(palm.z==140 && palm.oneWay && palm.bury>0 && palm.bury<14);
    assert(rooted.decorations[1].z==0 && !rooted.decorations[1].oneWay);
    assert(rooted.foes[0].hanging && rooted.guards[0]==palm.monkey().x && rooted.foes[0].z==227);
    Course original=jungleCourse(),copy;
    std::ifstream palms("Intermediate/Checks/PalmGrove.track");
    std::ostringstream grove;grove<<palms.rdbuf();
    assert(atelier(grove.str(),copy) && copy.decorations.size()==3);
    for(int i=0;i<3;++i)assert(copy.decorations[i].model==i+1 && copy.decorations[i].layer==-1);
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
    r.restart();r.x=40;r.z=26;r.step({});assert(r.grounded && r.z==26 && !r.vx);
    r.restart();r.x=68;r.vx=-6;r.step({-1});assert(r.vx>11 && r.vz==0);
    r.restart();r.x=26;r.vx=6;r.step({1});assert(r.x<=29 && !r.vx);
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
    copy.environment=3;assert(copy.meadow() && !copy.forest() && !copy.scorched(9999));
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
    std::ifstream blocks("Intermediate/Checks/Blocks.track");
    std::ostringstream blockData;blockData<<blocks.rdbuf();
    assert(atelier(blockData.str(),copy) && copy.blocks && copy.spawn.x==0);
    for(int dir:{-1,0,1}){
        r.start(copy);r.x=dir==0?48:dir>0?-26:138;r.vx=dir*2.5;
        r.step({});
        for(int tick=0;tick<75;++tick){
            r.step({tick<12?dir:0,false,true,tick==0});
            if(tick==16)r.vx=0;
        }
        assert(r.grounded && r.z==64);
    }
    r.restart();r.x=175;r.step({});r.step({0,false,true,true});
    for(int i=0;i<35;++i){r.step({0,false,true,false});assert(r.z<=36.1);}
    r.restart();r.x=187;r.step({});r.vx=6;
    double peak=0;
    for(int i=0;i<90 && r.x<420;++i){r.step({1});peak=std::max(peak,r.z);}
    assert(peak>39 && r.x>=420);
    r.restart();r.x=464;r.z=-255;r.vz=-4;r.rings=50;r.invincible=100;r.barrier=true;r.step({});
    assert(r.lives==2 && !r.rings && r.x==0 && r.z==0);
    r.restart();r.x=500;r.z=-30;r.vz=-4;r.shield=120;r.step({});assert(r.lives==2);
    r.restart();r.x=920;r.z=-60;
    for(int j=0;j<90;++j)r.step({-1});
    assert(r.z==-100 && r.x>=839 && r.x<845);
    std::ifstream pins("Intermediate/Checks/Pinned.track");
    std::ostringstream pinData;pinData<<pins.rdbuf();
    assert(atelier(pinData.str(),copy));
    assert(copy.spikes.at(0).width==72 && copy.spikes[0].z==-224 && copy.spikes[0].height==64);
    assert(copy.ceilingSpikes.at(0).height==80 && copy.ceilingSpikes[0].width==60);
    r.start(copy);r.x=1300;r.z=-200;
    for(int tick=0;tick<=75;++tick)r.patrol();
    assert(r.patrols[0].x==1300 && std::abs(r.patrols[0].z)<.001);
    for(double speed:{0.,6.,14.}){
        r.restart();r.x=744;r.z=64;r.grounded=true;r.vx=speed;
        for(int tick=0;tick<220 && r.x<825;++tick){
            double feet=r.z;r.step({1});assert(std::abs(r.z-feet)<18);
        }
        if(speed==0){assert(r.x<824 && r.z<200);continue;}
        assert(r.x>=825);
        if(speed>7)assert(!r.grounded && r.z>200 && r.vz>6);
        else assert(r.grounded && r.z==200);
    }
    for(double wall:{202.,258.,456.}){
        int dir=wall==202?1:-1;
        r.restart();r.x=wall-dir*20;r.z=-172;r.grounded=false;r.vx=dir*6;r.vz=5;r.attack=true;
        for(int tick=0;tick<18;++tick){
            r.step({dir,false,true,false});
            double edgeX=wall==202?202+(-48-r.z-28)*2/146:
                wall==258?257+(-48-r.z)/146:448+(64-r.z)/32;
            assert((r.x-edgeX)*dir<=-6.5 && r.z<-48);
        }
    }
    for(double at:{230.,430.}){
        r.restart();r.x=at;r.z=-256;r.grounded=true;
        for(int tick=0;tick<30;++tick){
            r.step({0,false,true,tick==0});assert(r.z<=-220);
        }
    }
    std::ifstream banks("Intermediate/Checks/Banks.track");
    std::ostringstream bankData;bankData<<banks.rdbuf();
    assert(atelier(bankData.str(),copy));
    for(int dir:{1,-1})for(int shape:{0,1})for(double speed:{1.,6.,8.5,12.}){
        double start=(dir==1?100:600)+shape*800;
        r.start(copy);r.x=start;r.z=0;r.step({});
        r.vx=dir*speed;r.rolling=speed>6;
        bool returned=false;
        double peak=0;
        for(int tick=0;tick<200 && (r.x-start)*dir<125;++tick){
            r.step({dir});
            peak=std::max(peak,r.z);
            if(r.vx*dir<-.25) {returned=true;break;}
        }
        if(speed==1)assert(returned && peak<176);
        else assert(!returned && peak>=175 && (r.x-start)*dir>=125);
    }
    std::ifstream spiral("Intermediate/Checks/Spiral.track");
    std::ostringstream twist;twist<<spiral.rdbuf();
    assert(atelier(twist.str(),copy) && copy.cameraMode==2);
    for(int at=232;at<304;++at)assert(copy.ground(at+1)>=copy.ground(at));
    for(double speed:{1.,6.,14.}){
        r.start(copy);r.x=232;r.z=-248;r.vx=speed;r.grounded=true;
        double launch=0;
        for(int i=0;i<180 && r.x<310;++i){r.step({1});launch=std::max(launch,r.vz);}
        assert(r.x>=310 && (speed<3 || launch>4));
    }
    for(int dir:{-1,1}){
        r.start(copy);r.x=dir>0?570:982;r.z=-197;r.vx=dir*6;r.grounded=true;
        double peak=-197,depth=0;
        for(int i=0;i<75;++i){
            r.step({dir});peak=std::max(peak,r.z);depth=std::max(depth,std::abs(r.treeDepth()));
        }
        assert(peak>-54 && depth>71 && r.corkIndex<0 && r.grounded && r.z==-197);
    }
    std::ifstream routes("Intermediate/Checks/Routes.track");
    std::ostringstream data5;data5<<routes.rdbuf();
    assert(atelier(data5.str(),copy) && copy.decks.empty() && copy.loops.at(0).count==2);
    // A single configured path must also accept the exit as an entrance.
    copy.loops[0].count=1;
    for(int dir:{-1,1}){
        r.start(copy);r.x=400-dir*130;r.vx=dir*6;
        for(int i=0;i<140 && !r.completed;++i)r.step({dir});
        assert(r.completed && r.loop<0 && std::abs(r.x-400-dir*100)<.01 && std::abs(r.z)<.01);
    }
    for(double speed:{5.,12.}){
        r.start(copy);r.x=900;r.z=-279;r.vx=speed;r.rolling=speed>7;
        bool launched=false;double peak=-279;
        for(int i=0;i<160;++i){
            r.step({launched?0:1});peak=std::max(peak,r.z);
            if(r.vz>6){launched=true;assert(std::abs(r.vx)<.01);}
        }
        assert(speed<7 ? !launched && peak<-168 : launched && peak>0 && r.z<-160);
    }
    // A steep sloped continuation is part of the pipe, even on older
    // tracks with no exported tangent. Entry speed alone determines height.
    Course bank;
    assert(atelier("Atelier1 0 1700\nground 0 0 0 0 0 0 0 0\nground 500 0 0 0 0 0 0 0\n"
        "ground 560 25 0 0 0 0 0 0\nground 578 69 0 0 0 0 0 0\nground 580 80 0 0 0 0 0 0\n"
        "ground 588 144 0 0 0 0 0 0\nground 1700 144 0 0 0 0 0 0\n"
        "fillet 500 0 80 80 0 0 0 0\nend",bank));
    for(double speed:{3.,5.,6.,10.}){
        double walkingPeak=0;
        for(bool roll:{false,true}){
            r.start(bank);r.x=500;r.vx=speed;r.rolling=roll;
            double peak=0;bool returned=false;
            for(int i=0;i<130;++i){
                r.step({1});peak=std::max(peak,r.z);
                returned|=r.vx<0 && r.x<500;
            }
            if(speed<6)assert(returned && peak<144 && std::abs(peak-speed*speed/.24)<.1);
            else assert(peak>144 && r.x>588);
            if(!roll)walkingPeak=peak;
            else assert(std::abs(peak-walkingPeak)<.01);
        }
    }
    std::ifstream edges("Intermediate/Checks/Edges.track");
    std::ostringstream edgeData;edgeData<<edges.rdbuf();
    assert(atelier(edgeData.str(),copy));
    for(double speed:{2.,6.,12.}){
        r.start(copy);r.x=587;r.z=47.74;r.vx=speed;r.rolling=speed>7;
        for(int tick=0;tick<15 && r.grounded;++tick)r.step({1});
        assert(!r.grounded && r.x>=601.91 && r.z>47 && r.vx>1 && std::abs(r.vz)<.1);
        for(int tick=0;tick<8;++tick)r.step({});
        assert(r.vz<0 && r.z<47);
    }
    r.start(copy);r.x=400;r.z=0;r.vx=12;r.rolling=true;
    for(int tick=0;tick<25 && r.grounded;++tick)r.step({1});
    assert(!r.grounded && r.vz>8 && r.vx>2 && r.x>516 && r.z>=47.73);
    for(int dir:{-1,1}){
        double pad=dir>0?900:1100;
        r.start(copy);r.x=pad+dir*27;r.z=-256;r.vx=-dir*6;r.step({-dir});
        assert(r.vx==dir*19 && r.springIndex>=0);
        r.start(copy);r.x=pad-dir*5;r.z=-224;r.vx=dir*6;
        for(int tick=0;tick<6;++tick){r.step({dir});assert(r.springIndex<0 && dir*r.vx>0);}
    }
    r.start(copy);
    r.map.pads={900};r.map.springZ={-130};r.map.springPower={12};r.map.padAngles={tau/2};
    r.x=900;r.z=-188;r.grounded=false;r.vz=6;r.step({0,false,true});
    assert(r.springIndex==0 && r.vz==-12);
    // A lower strip between connected top faces must not stop either
    // direction, even when a tapered wall ends under their common corner.
    copy.pads.clear();
    copy.decks={{200,300,45,20,30,150,125},
                {300,308,20,-105,30,125,0},
                {300,305,20,18.75,30,0,100},
                {305,390,18.75,-2.5,30,100,100}};
    for(int dir:{-1,1})for(double speed:{2.,6.,11.}){
        r.start(copy);
        r.support=dir>0?0:3;r.x=300-dir*30;r.z=r.deckTop(r.support,r.x);r.vx=dir*speed;
        for(int i=0;i<60 && dir*(r.x-300)<20;++i){
            r.step({dir});
            assert(r.grounded && r.vx*dir>0);
        }
        assert(dir*(r.x-300)>=20);
    }
    // A sagging bridge meets the short tapered end of a solid ledge.
    copy.decks={{294,454,-3,-3,1},{180,300,0,0,30,90,90},{300,300.4,0,-90,30,90,0}};
    r.start(copy);r.x=350;r.z=-3;r.support=0;r.vx=-5;
    for(int tick=0;tick<18;++tick)r.step({-1});
    assert(r.x<280 && r.grounded && r.z==0);
    // Old tracks can have a zero exit angle on a one-unit-wide riser.
    for(int dir:{-1,1}){
        std::ostringstream track;
        track<<"Atelier1 0 1700\n";
        auto point=[&](double x,double z){track<<"ground "<<850+dir*x<<" "<<z<<" 0 0 0 0 0 0\n";};
        point(-850,0);point(0,0);point(36,9);point(56,30);point(64,68);
        point(65,90);point(66,230);point(850,230);
        track<<"fillet "<<(dir>0?850:785)<<" 0 65 90 0 0 0 0\n"
             <<"spring "<<850-dir*145<<" 6 0 0 19 "<<dir*90<<" 0 0\nend";
        assert(atelier(track.str(),copy));
        r.start(copy);r.x=850-dir*118;r.z=0;r.vx=-dir*5;
        double peak=0;
        for(int tick=0;tick<80;++tick){r.step({-dir});peak=std::max(peak,r.z);}
        assert(peak>230);
    }
    std::cout<<"Gale Studio: cliff takeoff, bank launch and side spring contact OK\n";
    std::cout<<"Gale Studio: loop leads and quarter pipe momentum OK\n";
    std::cout<<"Gale Studio: tapered sides, ceilings, steep arcs, spike sizes and fish height OK\n";
    std::cout<<"Gale Studio: blocks, arc, alcove, one-way landings and death zones OK\n";
    std::cout<<"Gale Studio: contour entry, vertical walls, branches, lift width, directional springs and boss reward OK\n";
    std::cout<<"Gale Studio: curves, scenery, upper lane, cave traversal and headroom OK\n";
    std::cout<<"Gale Studio: island round trip, patrols, wall, ramp, loop, tunnel, lift and goal OK\n";
}
