#include "../Source/Gale/Run.h"
#include "../Source/Gale/Jungle.h"
#include <cassert>
#include <iostream>

int main()
{
    Gale::Run r;
    r.start(Gale::jungleCourse());
    auto& c=r.map;
    assert(c.jungle && c.hill() && c.ground(0)==0);
    assert(std::is_sorted(c.trail.begin(),c.trail.end(),[](auto a,auto b){return a.x<b.x;}));
    for(auto p:c.trail) assert((c.pit(p.x)?p.z>(p.x<6000?-360:-298):p.z>c.ground(p.x)) && p.x>=0 && p.x<c.finish);
    std::cout<<c.trail.size()<<" rings\n";
    // Check entry from the approach and exit on the same elevation.
    for(auto l:c.loops)
    {
        Gale::Run probe;
        probe.start(c);
        probe.x=l.x-3; probe.z=l.elevation; probe.vx=8;
        for(int i=0;i<120 && !probe.completed;++i) probe.step({1});
        assert(probe.completed && std::abs(probe.z-l.elevation)<1);
    }
    for(auto v:c.vines)
    {
        Gale::Run probe;
        probe.start(c);
        probe.x=v.left; probe.z=v.a-38; probe.vx=5; probe.grounded=false;
        probe.step({1});
        assert(probe.vineIndex>=0);
        probe.step({1,false,true,true});
        assert(probe.vineIndex<0 && probe.vz>0);
    }
    assert(c.passages.size()==4);
    for(size_t j=0;j<c.passages.size();++j)
    {
        auto& path=c.passages[j];
        auto a=path.line.front(),b=path.line.back();
        assert(std::abs(a.z-c.ground(a.x))<.01);
        if(!path.spiral) assert(std::abs(b.z-c.ground(b.x))<.01);
        for(double speed:{1.,6.,14.})
        {
            Gale::Run probe;
            probe.start(c);
            for(size_t gate=0;gate<c.decks.size();++gate)
                if(c.decks[gate].type==Gale::DashGate) probe.trigger[gate]=0;
            probe.x=a.x-10; probe.z=c.ground(probe.x); probe.vx=speed;
            probe.miniCleared=!path.spiral;
            for(int t=0;t<40 && probe.passageIndex<0;++t) probe.step({1});
            assert(probe.passageIndex==int(j));
            for(int t=0;t<420 && probe.passageIndex>=0;++t)
            {
                double oldX=probe.x,oldZ=probe.z;
                probe.step({1});
                assert(std::hypot(oldX-probe.x,oldZ-probe.z)<17);
            }
            assert(probe.passageIndex<0 && probe.grounded && probe.x==b.x && probe.z==b.z);
            probe.step({1});
            assert(probe.grounded && probe.x>b.x && std::abs(probe.z-b.z)<5);
        }
    }
    // Both arena floors must be level, including the bridge landing.
    for(double center:{c.second-256,c.bridgeX})
        for(int dx=-148;dx<=148;++dx)
            assert(c.ground(center+dx)==c.ground(center));
    Gale::Run fight;
    fight.start(c);
    fight.x=c.second-256;
    fight.z=c.ground(fight.x);
    fight.step({});
    assert(fight.health==6);
    fight.arenaTime=205;
    assert(fight.flameReach()==100);
    fight.miniCleared=true;
    fight.arenaTime=120;
    assert(!fight.canHitShip());
    fight.arenaTime=204;
    assert(fight.canHitShip());
    fight.islandAttack();
    assert(fight.shots.size()==1);
    fight.arenaTime=288;
    assert(fight.behindWater() && !fight.canHitShip());
    // Exercise every flush fixed joint independently of nearby launch pads.
    auto lanes=c;
    lanes.guards.clear();lanes.foes.clear();lanes.boxes.clear();lanes.pads.clear();
    lanes.spikes.clear();lanes.loops.clear();
    int joints=0;
    for(size_t i=0;i<lanes.decks.size();++i)
    {
        auto a=lanes.decks[i];
        if(a.type!=11 && a.type!=1) continue;
        for(auto b:lanes.decks)
        {
            if(b.left!=a.right || a.b!=b.a || (b.type!=1 && b.type!=11)) continue;
            for(double speed:{2.,6.,11.})
            {
                Gale::Run test;
                test.start(lanes);
                test.x=a.right-14; test.support=int(i);
                test.z=test.deckTop(i,test.x); test.vx=speed;
                test.miniCleared=test.x>c.second;
                for(int t=0;t<60 && test.x<b.left+10;++t) test.step({1});
                if(!test.grounded || test.x<b.left+10 || std::abs(test.z-b.height(test.x,0,0))>18)
                {
                    std::cerr<<"Joint failed at "<<b.left<<" speed "<<speed<<" got "<<test.x<<" z "<<test.z<<" expected "<<b.height(test.x,0,0)<<"\n";
                    return 1;
                }
            }
            ++joints;
        }
    }
    std::cout<<joints<<" joints\n";
    // Check optional routes independently of the continuous replay.
    for(auto button:c.switches)
    {
        Gale::Run probe;
        probe.start(c);probe.x=button.x;probe.z=button.z-5;
        probe.islandEvents();
        assert(probe.drainTick==0);
        probe.ticks=105;
        assert(probe.waterAt(17100)==-730 && probe.waterAt(16800)==-440);
        for(size_t j=0;j<c.decks.size();++j)
            if(c.decks[j].type==Gale::FloodGate) assert(probe.hiddenDeck(j));
    }
    for(auto ring:c.largeRings)
    {
        Gale::Run probe;
        probe.start(c);probe.x=ring.x;probe.z=ring.z-16;
        probe.islandEvents();probe.islandEvents();
        assert(probe.score==50);
    }
    Gale::Run room;
    room.start(c);room.x=5416;room.z=-140;room.vz=-6;room.grounded=false;room.attack=true;
    for(int i=0;i<120 && room.z<-90;++i) room.step({0,true});
    assert(room.opened[c.springMonitor] && room.z>=-90);
    Gale::Run secret;
    secret.start(c);secret.x=7919;secret.z=-100;secret.vx=7;
    for(int i=0;i<40;++i) secret.step({0,true});
    assert(secret.z<-235);
    for(int i=0;i<30 && secret.vx!=0;++i) secret.step({});
    secret.step({-1,true,true,true});
    for(int i=0;i<22;++i) secret.step({-1});
    assert(secret.megaMask&2);
    Gale::Run pit;
    pit.start(c);pit.x=13863;pit.z=c.ground(13863)+41;pit.vz=-4;pit.grounded=false;pit.shield=180;
    for(int i=0;i<38;++i) pit.step({});
    assert(pit.pitCleared);
    pit.step({1,true,true,true});
    for(int i=0;i<60;++i) pit.step({1});
    assert(pit.x>14000 && pit.z>-480);
    Gale::Run ramp;
    ramp.start(c); ramp.x=19964;ramp.z=-16;ramp.vx=6;
    ramp.step({1});
    assert(ramp.launchTime);
    for(int i=0;i<80 && !ramp.grounded;++i) ramp.step({1});
    assert(ramp.support>=0 && c.decks[ramp.support].type==Gale::FragileLip);
    Gale::Run bend;
    bend.start(c);bend.x=18114;bend.z=c.ground(bend.x);bend.vx=-8;
    bend.step({-1,true});
    assert(bend.wallRun);
    for(int i=0;i<60;++i) bend.step({});
    assert(!bend.wallRun && bend.vx>0 && bend.z>=-91);
    unsigned ridden=0;
    bool mini=false,finalFight=false;
    for(int i=0;i<14000 && !r.won;++i)
    {
        bool boss=r.arenaTime && r.health;
        int direction=boss?(r.craft().x>r.x?1:-1):1;
        bool jump=r.grounded && (boss || i%92==0 || std::abs(r.vx)<.1);
        bool charge=(r.x>2080 && r.x<2112) || (r.x>16460 && r.x<16504) || (r.x>21200 && r.x<21242);
        if(r.drainTick<0 && r.x>16992 && r.x<17800)
        {
            double gap=(r.z>50?17272.:r.z>-320?c.switches.back().x:c.switches.front().x)-r.x;
            direction=std::abs(gap)<8?0:gap>0?1:-1; jump=false;
        }
        if(r.x>5850 && r.x<6496) jump=false;
        if(r.swing>=0) jump=r.grip(r.swing).x>c.swings[r.swing].x+90;
        if(r.raid()) {direction=r.raider().x>r.x?1:-1; jump=r.grounded;}
        if(r.goalVisible()) {direction=r.x<c.finish?1:-1;jump=false;}
        if((boss && !r.mini()) || (r.miniCleared && r.defeat))
        {
            double target=c.finish+(boss?(r.craft().x>c.finish?108:-108):0);
            double diff=target-r.x-r.vx*(r.grounded?7.:11.);
            direction=std::abs(diff)<1?0:diff>0?1:-1;
            jump=boss && r.grounded && r.canHitShip();
        }
        if(!r.arenaTime && r.x>c.bridgeX-140 && r.x<c.finish) jump=false;
        if(charge && r.grounded) r.step({1,r.charge==0,true,r.charge==0});
        else r.step({direction,false,true,jump});
        if(r.passageIndex>=0) ridden|=1u<<r.passageIndex;
        mini |= r.arenaTime && r.mini();
        finalFight |= r.arenaTime && !r.mini();
        assert(std::isfinite(r.x) && std::isfinite(r.z));
    }
    std::cout<<"end "<<r.x<<" "<<r.won<<"\n";
    assert(ridden==15 && r.raidEnd>=0 && r.drainTick>=0 && r.chase==1800 && r.goalVisible());
    assert(mini && finalFight && r.miniCleared && r.health==0);
    return !r.won;
}


