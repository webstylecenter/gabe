#include "../Source/Gale/Hill.h"
#include "../Source/Gale/Run.h"
#include <iostream>
#include <cassert>
using namespace Gale;
int main()
{
    Run r;
    r.start(hillside());
    if(!r.map.hill()) return 0;
    for(size_t i=1;i<r.map.profile.size();++i) assert(r.map.profile[i].x>r.map.profile[i-1].x);
    std::cout<<r.map.guards.size()<<" foes, "<<r.map.trail.size()<<" rings\n";
    for(double seam:{r.map.beacon,r.map.second})
    {
        r.x=seam; r.z=r.map.ground(seam);
        r.step({}); r.damage(); assert(r.x==seam);
    }
    for(auto marker:r.map.posts)
    {
        r.restart(); r.x=marker.x; r.z=marker.z;
        r.encounters(r.center());
        assert(r.respawn==marker.x);
        r.damage();
        assert(r.x==marker.x && r.z==marker.z);
    }
    r.restart();
    r.step({-1});assert(r.facing==-1);
    r.step({1});assert(r.facing==1);
    for(auto l:r.map.loops)
    {
        r.restart();r.x=l.x-3;r.z=l.elevation;r.vx=6;r.shield=60;
        r.step({1});
        assert(r.loop>=0);
        for(int i=0;i<130 && r.loop>=0;++i) r.step({1});
        assert(r.completed==1);
    }
    r.restart();
    for(auto& d:r.map.decks)
    {
        if(d.type==1) assert(d.height((d.left+d.right)*.5,0,14)==d.a-14);
        if(d.type==2) assert(d.height(d.left,0,0)!=d.height(d.left,50,0));
    }
    for(auto t:r.map.tunnels)
    {
        r.x=(t.left+t.right)*.5; r.z=r.map.ground(r.x);
        assert(r.underground());
        if(t.z!=0)
        {
            r.restart();
            r.x=t.left-2;r.z=t.z;r.vx=6;
            r.step({1});
            assert(r.chuteIndex>=0);
            for(int j=0;j<140 && r.chuteIndex>=0;++j) r.step({1});
            assert(r.x==t.right && r.chuteIndex<0);
        }
    }
    // Check the leading edge and the underside at high speed, independent
    // of the current level layout. A jump through a log bridge is allowed.
    {
        Run probe;
        Course c;
        c.profile={{-100,0},{800,0}};
        c.beacon=500;c.second=600;c.finish=800;
        c.decks={{100,220,72,72,0},{250,350,68,68,1},{400,464,84,84,3}};
        probe.start(c);
        probe.x=85; probe.vx=16;
        probe.step({1});
        assert(probe.x==92 && !probe.vx);
        probe.x=130;probe.z=6;probe.vz=12;probe.grounded=false;probe.attack=true;
        probe.step({0,false,true});
        assert(probe.z==9 && probe.vz==0);
        probe.x=236;probe.z=24;probe.vx=-16;probe.vz=0;
        probe.step({-1});
        assert(probe.x==228 && probe.vx==0);
        probe.vx=0;
        probe.x=300;probe.z=25;probe.vz=15;
        probe.step({0,false,true});
        assert(probe.z==40);
        probe.x=432+c.decks[2].shift(probe.ticks);probe.z=84;probe.support=2;probe.grounded=true;
        for(int i=0;i<140;++i)
        {
            probe.step({});
            assert(std::abs(probe.x-432-c.decks[2].shift(probe.ticks))<.001);
        }
    }
    {
        Run probe;
        Course c;
        c.profile={{-100,0},{800,0}};
        c.beacon=500;c.second=600;c.finish=800;
        c.guards={180,340,464,550};
        c.foes={{Kind::Wasp,90},{Kind::Crab,16},{Kind::Crawler,16},{Kind::Fish,-90}};
        probe.start(c);
        probe.x=105;
        for(int i=0;i<36;++i) probe.patrol();
        assert(probe.shots.size()==3);
        assert(probe.guard(0).x==180 && probe.guard(2).x<464);
        probe.vx=6;
        probe.step({-1});
        assert(probe.skid && probe.facing==-1 && probe.vx==5.5);
    }
    r.restart();
    for(int i=0;i<12000 && !r.arenaTime;++i)
    {
        bool jump=r.grounded && r.ticks>90 && std::abs(r.vx)<.25;
        for(auto b:r.map.boxes)
            if(r.grounded && b.x-r.x>22 && b.x-r.x<60 && std::abs(b.z-r.z)<44) jump=true;
        for(auto s:r.map.spikes) if(s.x-r.x>32 && s.x-r.x<115 && r.grounded) jump=true;
        for(double gx:r.map.guards)
            if(gx-r.x>65 && gx-r.x<180 && r.grounded) jump=true;
        // Take the upper cliff instead of walking into the lower cache.
        if(r.grounded && r.x>2860 && r.x<2910) jump=true;
        if(r.x>=3000 && r.x<3520) jump=r.grounded && r.x>=3265 && r.x<3277;
        if(r.grounded && r.x>=3520 && r.x<3552) jump=true;
        r.step({1,false,true,jump});
        for(auto e:r.events) if(e.cue==Cue::Hit) std::cout<<"hit "<<e.where.x<<" rings "<<r.rings<<"\n";
    }
    for(int i=0;i<4500 && r.x>=r.map.finish-1300 && !r.won;++i)
    {
        int dir=r.health && r.arenaTime ? (r.craft().x+16*3.1*std::cos(r.arenaTime*.021)>r.x+r.vx*6 ? 1:-1) : 1;
        r.step({dir,false,true,r.grounded});
    }
    assert(r.won && !r.health && r.respawn>=r.map.second);
    std::cout<<"health "<<r.health<<" lives "<<r.lives<<"\n";
    std::cout<<"position "<<r.x<<" loops "<<r.completed<<" arena "<<r.arenaTime<<std::endl;
}
