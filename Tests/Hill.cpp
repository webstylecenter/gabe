#include "../Source/Gale/Hill.h"
#include "../Source/Gale/Run.h"
#include <iostream>
#include <fstream>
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
            auto ahead=r.chuteAhead(23);
            assert(ahead.x>r.x && std::abs(ahead.z-r.z-17)<1);
            r.shots.push_back({{r.x,1100},3,0,2});
            r.step({});
            assert(r.shots.back().life==1);
            r.step({});
            assert(std::none_of(r.shots.begin(),r.shots.end(),[](auto q){return q.p.z==1100;}));
            for(int j=0;j<140 && r.chuteIndex>=0;++j) r.step({1});
            assert(r.x==t.right && r.chuteIndex<0);
        }
    }
    {
        Course c;
        c.profile={{-100,0},{2200,0}};
        c.beacon=1400;c.second=1600;c.finish=2200;
        c.decks={{200,264,128,128,2},{350,414,80,80,5},{550,566,64,64,9}};
        Run a;
        a.start(c);
        // The lift overtakes the player's feet just before the jump apex.
        a.x=232;a.ticks=28;a.z=a.deckTop(0,a.x)+.2;
        a.grounded=false;a.vz=.1;
        a.step({});
        assert(!a.grounded && a.support==-1);
        // Cross a sinking platform after the initial eight-pixel dip.
        a.restart();a.x=380;a.ticks=15;a.trigger[1]=0;
        a.z=74;a.vz=-3;a.grounded=false;
        a.step({});
        assert(a.support==1 && a.z==72);
        a.x=1000;a.support=-1;a.ticks=100;a.step({});
        assert(a.age(1)<0);
        a.shots.push_back({{549,32},3,0,30});
        a.step({});
        assert(a.shots.empty());
        a.trigger[2]=a.ticks;
        a.shots.push_back({{549,32},3,0,30});
        a.step({});
        assert(a.shots.size()==1);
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
        probe.x=85;probe.z=4; probe.vx=16;
        probe.step({1});
        assert(probe.x==91 && !probe.vx);
        probe.x=130;probe.z=6;probe.vz=12;probe.grounded=false;probe.attack=true;
        probe.step({0,false,true});
        assert(probe.z==12 && probe.vz==0);
        probe.x=236;probe.z=24;probe.vx=-16;probe.vz=0;
        probe.step({-1});
        assert(probe.x==227 && probe.vx==0);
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
        probe.patrol();
        assert(probe.guard(0).x==176 && !probe.patrols[2].active);
        for(int i=1;i<30;++i) probe.patrol();
        assert(probe.shots.empty());
        probe.patrol();
        assert(probe.shots.size()==1 && probe.shots.front().delay==15);
        for(int i=31;i<127;++i) probe.patrol();
        assert(probe.guard(1).x==276.5);
        probe.x=130;
        for(int i=127;i<188;++i) probe.patrol();
        assert(probe.shots.size()==3 && probe.shots.back().dz==4);
        probe.restart();probe.x=290;
        for(int i=0;i<151;++i) probe.patrol();
        assert(probe.guard(3).z==-90 && probe.guard(2).x<464);
        probe.restart();probe.x=105;
        probe.vx=6;
        probe.step({-1});
        assert(probe.skid && probe.facing==-1 && probe.vx==5.5);
    }
    {
        Course c;
        c.profile={{-100,0},{1200,0}};
        c.beacon=800;c.second=900;c.finish=1600;
        c.decks={{100,164,64,64,4},{200,296,80,80,7},{350,366,64,64,9},
                 {420,484,80,80,5},{550,614,180,180,6,96}};
        c.boxes={{720,80}};
        Run a;
        a.start(c);
        a.x=130;a.z=28;a.grounded=false;a.vz=12;
        a.step({});
        assert(a.z==40 && a.vz>0);
        for(int i=0;i<120 && !a.grounded;++i) a.step({});
        assert(a.support==0 && a.z==64);
        a.x=208;a.z=82;a.vz=-3;a.grounded=false;
        a.step({});
        assert(a.support==1);
        for(int i=0;i<16;++i) a.step({});
        assert(a.support==1);
        a.step({});
        assert(!a.grounded && a.fallTime(1,208)==0 && a.fallTime(1,248)<0);
        for(double speed:{4.49,4.5})
        {
            a.restart();a.x=344;a.vx=speed;a.rolling=true;
            a.solidContacts(340,0,true);
            assert((a.age(2)==0)==(speed>=4.5));
        }
        a.restart();a.x=450;a.z=82;a.vz=-3;a.grounded=false;a.step({});
        for(int i=0;i<29;++i) a.step({});
        assert(a.support==3 && a.z==72);
        a.step({});assert(!a.grounded);
        a.restart();a.x=678;a.z=180;a.support=4;
        for(int i=0;i<200;++i)
        {
            a.step({});
            assert(a.support==4 && std::abs(std::hypot(a.x-582,a.z-180)-96)<.01);
        }
        a.restart();a.x=720;a.z=33;a.vz=6;a.grounded=false;a.attack=true;
        a.step({0,false,true});
        assert(!a.opened[0] && a.vz==0);
        for(int i=0;i<16;++i) a.step({});
        assert(a.boxRise(0)==32);
        for(int i=0;i<16;++i) a.step({});
        a.z=98;a.vz=-5;a.grounded=false;a.attack=true;a.step({});
        assert(a.opened[0] && a.rings==10 && a.vz>0);
    }
    {
        Course c;
        c.profile={{-100,0},{1800,0}};
        c.beacon=800;c.second=900;c.finish=1600;
        c.guards={300,330};
        c.foes={{Kind::Ambush,32},{Kind::Missile,48}};
        Run a;
        a.start(c);
        a.patrol();
        assert(a.patrols[0].hidden && a.patrols[1].hidden);
        a.x=220;
        for(int i=0;i<60;++i) a.patrol();
        assert(!a.patrols[0].hidden && a.shots.empty() && a.guard(1).z==48);
        for(int i=0;i<20;++i) a.patrol();
        assert(a.shots.size()==1 && a.guard(1).x<330 && a.guard(1).z==16);
        a.restart(); a.x=220;
        for(int i=0;i<50;++i) a.patrol();
        a.x=370;
        for(int i=0;i<30;++i) a.patrol();
        assert(a.patrols[1].cruising && a.guard(1).x>330);
        c.guards.clear();c.foes.clear();
        c.decks={{200,328,80,80,8}};
        a.start(c);
        for(int phase=0;phase<8;++phase)
        {
            a.restart();a.rings=1;a.support=0;a.x=250;a.z=80;a.ticks=phase*8;
            a.step({});
            assert(a.rings==(phase<2 ? 0 : 1));
        }
    }
    for(auto d:r.map.decks) if(d.type==8)
        for(double at=d.left;at<d.right;at+=4)
        {
            assert(!r.map.covered(at));
            assert(r.map.ground(at)+42<=d.a-d.depth());
        }
    r.restart();
    r.x=13680; r.z=r.map.ground(r.x);
    assert(r.underground());
    r.z=0; assert(!r.underground());
    assert(r.map.climbs.size()==2);
    for(auto ramp:r.map.climbs)
    {
        r.restart(); r.x=ramp.left-1; r.z=r.map.ground(r.x); r.vx=3;
        for(int t=0;t<100 && r.x<ramp.right;++t) r.step({1});
        assert(r.x>=ramp.right && r.z>=r.map.ground(ramp.right)-1);
    }
    int lifts=0,piers=0;
    for(size_t i=0;i<r.map.decks.size();++i)
    {
        auto d=r.map.decks[i];
        if(!d.pier()) continue;
        assert(d.solid());
        for(int dir:{-1,1})
        {
            r.restart();
            double edge=dir>0 ? d.left : d.right;
            r.x=edge-dir*4; r.z=r.map.ground(r.x); r.vx=8*dir;
            r.solidContacts(edge-dir*12,r.z,true);
            assert(r.x==edge-dir*9 && r.vx==0);
        }
        if(d.type==13) { ++piers; continue; }
        ++lifts;
        r.restart(); r.shield=500; r.x=(d.left+d.right)*.5;
        r.support=int(i); r.grounded=true; r.z=r.deckTop(i,r.x);
        for(int t=0;t<240;++t)
        {
            r.step({});
            assert(r.support==int(i) && std::abs(r.z-r.deckTop(i,r.x))<.01);
            assert(r.z-d.depth()<=r.map.ground(r.x));
        }
    }
    assert(lifts==4 && piers==2);
    r.restart();
    // Take the lower entrance at speed, without jumping or holding down.
    r.x=5656; r.z=r.map.ground(r.x); r.vx=6;
    int bends=0,fan=0;
    for(int tick=0;tick<410 && r.x<7930;++tick)
    {
        int prior=r.chuteIndex;
        r.step({1});
        if(prior<0 && r.chuteIndex>=0) ++bends;
    }
    for(size_t i=0;i<r.map.trail.size();++i)
    {
        auto p=r.map.trail[i];
        if(p.x>=7432 && p.x<=7600 && p.z>=344 && r.taken[i]) ++fan;
    }
    assert(bends==2 && fan>=18 && r.x>=7930 && r.z>=150);
    std::cout<<bends<<" bends, "<<fan<<" fan rings collected\n";
    r.restart();
    // The second exit is above another playable lane.
    for(double height:{64.,-384.})
    {
        r.restart(); r.x=17320; r.z=height; r.vx=6; r.shield=180;
        int entered=0;
        for(int tick=0;tick<120 && r.x<17600;++tick)
        {
            double before=r.z;
            r.step({1});
            assert(std::abs(r.z-before)<17);
            if(r.chuteIndex>=0) ++entered;
        }
        assert(r.x>=17600 && r.grounded);
        if(height>0) assert(entered && r.z==-192);
        else assert(!entered && r.z==-384);
    }
    r.restart();
    // Test every non-solid placement on the real map. Some joins share
    // a height with their neighbour and one launches a spring on contact.
    Run isolated;
    Course flat;
    flat.profile={{-100,-1000},{31000,-1000}};
    flat.beacon=30500;flat.second=30600;flat.finish=31000;
    flat.decks.resize(1);
    isolated.start(flat);
    int landings=0;
    for(size_t i=0;i<r.map.decks.size();++i)
    {
        auto d=r.map.decks[i];
        if(d.solid()) continue;
        // Keep the actual width, slope and phase. Isolate the underside
        // from the map's rock obstacles, monitors and other walkable layers.
        isolated.map.decks[0]=d;
        isolated.restart();
        isolated.x=(d.left+d.right)*.5+d.shift(1);
        isolated.z=isolated.deckTop(0,isolated.x)-d.depth()-45;
        double startZ=isolated.z;
        isolated.grounded=false;isolated.vz=12;
        isolated.step({});
        assert(isolated.z==startZ+12 && !isolated.grounded);
        bool reached=false;
        for(int time:{0,45,95,140})
        {
            r.restart();r.ticks=time;r.shield=200;
            r.x=(d.left+d.right)*.5+d.shift(time+1);
            r.z=r.deckTop(i,r.x)+3;r.grounded=false;r.vz=-8;
            r.step({});
            bool contact=std::abs(r.z-r.deckTop(i,r.x))<.1;
            if(contact && (r.grounded || (r.cooldown && r.vz>0)))
            { reached=true;break; }
        }
        if(!reached) std::cerr<<"unreachable "<<d.left<<" "<<d.type<<"\n";
        assert(reached);
        ++landings;
    }
    std::cout<<landings<<" one-way landings checked\n";
    // Reproduce the first two screenshots from a standing start.
    r.restart();r.x=560;r.z=r.map.ground(r.x);
    for(int i=0;i<50;++i) r.step({0,false,true,i==0});
    assert(r.grounded && r.z==96 && r.opened[1]==0);
    // Turn back on the same narrow shelf without clipping through its edge.
    r.vx=2;
    for(int i=0;i<34;++i)
    {
        r.step({-1});
        assert(r.facing==-1 && r.grounded && r.z==96);
    }
    r.restart();r.x=2940;r.z=r.map.ground(r.x);
    for(int i=0;i<80 && r.x<3010;++i) r.step({1});
    assert(r.x>=2984 && r.x<2992 && r.z==176);
    // Follow eight branches with directional and jump input only.
    // Wait counts set the phase of the pendulum and the return lift.
    struct Route { double start,height,finish; int wait; bool jump,hold; int jumpFrom=0; };
    const Route routes[]={
        {2940,176,3480,0,true,true},{4880,176,5480,7,true,true,2},
        {5970,320,6870,0,false,false},{6500,576,6880,0,false,false},
        {11460,-128,12300,73,true,false},{19184,128,19400,0,true,true},
        {21100,160,21700,0,false,false},{22120,416,22480,0,false,false}
    };
    for(auto route:routes)
    {
        r.restart();r.x=route.start;r.z=route.height;
        for(int frame=0;frame<600 && r.x<route.finish;++frame)
        {
            bool go=frame>=route.wait;
            r.step({go?1:0,false,route.hold,go && route.jump && frame>=route.jumpFrom && r.grounded});
            assert(r.lives==3 && !r.shield);
            if(route.start==11460) assert(r.z<0);
        }
        assert(r.x>=route.finish);
    }
    // Check clearances at the recorded floor and wall spikes independently.
    for(auto p:r.map.wallTeeth)
    {
        r.restart();r.x=p.x-38;r.z=p.z-16;r.rings=1;
        r.encounters(r.center());assert(!r.rings);
        r.restart();r.x=p.x-48;r.z=p.z-16;r.rings=1;
        r.encounters(r.center());assert(r.rings==1);
    }
    for(auto p:r.map.teeth)
    {
        r.restart();r.x=p.x;r.z=p.z+30;r.rings=1;
        r.encounters(r.center());assert(!r.rings);
    }
    // Camera-derived approach to the three cave robots in recording 2.
    r.restart();r.z=-192;
    const int camera[]={2862,2897,2975,3070,3169,3194,3194,3194,3194,3194};
    int ignitions=0;
    for(int tick=0;tick<135;++tick)
    {
        int k=tick/15;
        r.x=10360+camera[k]+(camera[k+1]-camera[k])*(tick%15)/15.;
        r.patrol();
        for(size_t i=0;i<r.patrols.size();++i)
        {
            double home=r.map.guards[i];
            auto& foe=r.patrols[i];
            if(home<13336 || home>13488 || !foe.cruising || std::abs(home-foe.x)!=2) continue;
            assert(foe.direction==1 && foe.z==-176);
            int expected=home==13336 ? 76 : home==13412 ? 106 : 109;
            assert(std::abs(tick-expected)<=4);
            ++ignitions;
        }
    }
    assert(ignitions==3);
    // Local recordings are optional. Replay using ordinary controls only.
    for(int act:{1,2,3})
    {
        std::ifstream source("LocalFan/route"+std::to_string(act)+".txt");
        if(!source) continue;
        std::string keys;source>>keys;
        r.restart(); r.x=act==1?0:act==2?r.map.beacon:r.map.second;
        r.z=r.map.ground(r.x);
        int bendsSeen=0,ride=0;
        bool cache=false,above=false,wall=false;
        for(char key:keys) for(int frame=0;frame<8;++frame)
        {
            assert(key>='0' && key<='7');
            int old=r.chuteIndex;
            r.replayCommand(key-'0',frame);
            if(old<0 && r.chuteIndex>=0) ++bendsSeen;
            if(r.support>=0 && r.map.decks[r.support].type==6) ++ride;
            cache|=r.x<10470 && r.z==0;
            above|=r.x>13488 && r.x<13744 && r.z==192 && r.grounded;
            wall|=r.x>23160 && r.x<23236 && r.z<0;
        }
        assert(r.lives==3 && r.ticks==int(keys.size())*8);
        if(act==1) assert(r.completed && bendsSeen==2 && r.x>9400);
        if(act==2) assert(cache && ride>45 && above && bendsSeen && r.x>18100);
        if(act==3)
        {
            assert(wall && bendsSeen && r.x>29100);
            int columns=0;
            for(size_t j=0;j<r.map.decks.size();++j)
            {
                auto d=r.map.decks[j];
                if(d.type==9 && d.left>=20720 && d.right<=20912 && r.age(j)>=0) ++columns;
            }
            assert(columns==6);
        }
        std::cout<<"Replay "<<act<<" passed, "<<r.ticks<<" steps, x="<<r.x<<"\n";
    }
    // Exercise map placements with the normal floor and neighbouring slabs.
    r.restart();r.x=3720;r.z=428;r.vz=-5;r.grounded=false;
    r.step({});
    assert(r.support>=0 && r.map.decks[r.support].type==7);
    for(int i=0;i<30;++i) r.step({});
    assert(r.z<432);
    r.restart();r.x=12252;r.z=66;r.vz=-3;r.grounded=false;
    r.step({});
    assert(r.grounded && r.z==64);
    r.restart();
    // No jump input and no invulnerability. The bank must release the
    // runner before the adjacent flat deck can zero the vertical velocity.
    for(double speed:{6.,8.,10.})
    {
        r.restart();r.x=12350;r.z=31;r.vx=speed;
        for(int j=0;j<90 && r.grounded;++j) r.step({1,true});
        assert(!r.grounded && r.support==-1 && r.rolling && r.attack);
        assert(r.x<12576 && r.z>158 && r.vz>3 && r.vz>5*r.vx);
        double upSpeed=r.vz,peak=r.z;
        r.step({1,true});
        assert(std::abs(r.vz-(upSpeed-.21875))<.001);
        for(int j=0;j<110 && !r.grounded;++j)
        {
            r.step({1,true});
            peak=std::max(peak,r.z);
            assert(!r.stun && !r.shield && r.lives==3);
        }
        assert(peak>(speed==6?190:250) && r.grounded);
        if(speed>=8) assert(r.x>12672);
    }
    r.restart();r.x=12350;r.z=31;r.vx=4;
    for(int j=0;j<100;++j) r.step({1,true});
    assert(r.x<12576 && r.z<120);
    // Roll from the log bridge down the return curve and into the loop.
    for(double speed:{6.,10.})
    {
        r.restart();r.x=12810;r.z=176;r.vx=speed;
        bool bottom=false;
        for(int j=0;j<240 && !r.completed;++j)
        {
            double prior=r.z;
            r.step({1,true});
            if(r.x>=12980 && r.x<13480 && r.loop<0)
            {
                assert(r.grounded && r.z>=0 && r.z<=prior+.01 && prior-r.z<14);
                if(r.x>13280) {assert(r.z==0 && r.rings>=7); bottom=true;}
            }
        }
        assert(bottom && r.completed==1 && r.lives==3);
    }
    // The low lane runs under the entire face at the same ceiling height.
    r.restart();r.x=13086;r.z=r.map.ground(r.x);r.vx=6;
    for(int j=0;j<22;++j)
    {
        r.step({1,false,true,j==0}); // Jump over the horizontal spring.
        assert(r.z<-100 && r.underground());
    }
    assert(r.x>13192);
    // Second waterfall. Damage scatters rings, death restores the pickups.
    r.restart();r.respawn=16578;r.respawnZ=176;
    r.x=r.respawn;r.z=r.respawnZ;
    for(int pass=0;pass<2;++pass)
    {
        r.vx=6;
        for(int j=0;j<51;++j)
        {
            r.step({1,true});
            assert(r.grounded && r.z>=-10);
        }
        assert(r.rings==8 && r.x>16850);
        if(pass==0)
        {
            r.damage();
            assert(r.lives==3 && !r.rings && std::count(r.taken.begin(),r.taken.end(),1)==8);
            r.shield=0;
            r.damage();
            assert(r.lives==2 && !r.rings && r.x==16578 && r.z==176);
            assert(std::count(r.taken.begin(),r.taken.end(),1)==0);
        }
    }
    // The old descending shortcut is closed. Jump the risers instead.
    r.restart();r.x=15820;r.z=64;r.vx=6;r.shield=180;
    for(int j=0;j<30;++j) r.step({1});
    assert(r.x==15879 && r.z==64 && r.vx==0);
    r.restart();r.x=15820;r.z=64;r.vx=4;r.shield=180;
    for(int j=0;j<110;++j)
    {
        r.step({1,false,true,j==7 || j==65});
        assert(r.z>=64 && r.chuteIndex<0);
        if(j==60) assert(r.grounded && r.z==128);
    }
    assert(r.x>16112 && r.z>=176);
    // Walk left from the waterfall to the shield alcove.
    r.restart();r.x=16356;r.z=-256;r.vx=-4;r.shield=180;
    for(int j=0;j<80;++j) r.step({-1});
    assert(r.underground() && r.x<=16090 && r.z==-336);
    r.restart();
    assert(Run::combo(1)==100 && Run::combo(3)==500 && Run::combo(4)==1000 && Run::combo(16)==10000);
    assert(Run::timeBonus(1799)==50000 && Run::timeBonus(1800)==10000 && !Run::timeBonus(18000));
    for(int i=0;i<280;++i) r.flyBoss();
    assert(r.bossX==0 && r.wreckingBall().z==r.craft().z);
    for(int i=0;i<120;++i) r.flyBoss();
    assert(r.bossX==0 && std::abs(r.wreckingBall().z-r.craft().z+128)<.01);
    for(int i=0;i<127;++i) r.flyBoss();
    assert(r.bossX==-31.75);
    r.restart();
    // Complete run through both seams and the boss, without setting position.
    std::ifstream full("LocalFan/full.txt");
    std::string buttons;full>>buttons;
    assert(!buttons.empty());
    int hits=0,previous=-100;
    for(char key:buttons) for(int frame=0;frame<8;++frame)
    {
        int hp=r.health,prior=r.score;
        r.replayCommand(key-'0',frame);
        assert(r.lives>=3);
        if(hp>r.health)
        {
            assert(r.ticks-previous>=32);
            assert(r.score-prior==(r.health?0:1000));
            ++hits;previous=r.ticks;
        }
    }
    assert(hits==8 && r.defeat>=180);
    assert(r.won && !r.health && r.respawn>=r.map.second);
    std::cout<<"health "<<r.health<<" lives "<<r.lives<<"\n";
    std::cout<<"position "<<r.x<<" loops "<<r.completed<<" arena "<<r.arenaTime<<std::endl;
}
