#pragma once
#include "Sunbreak.h"

namespace Gale
{
struct Input { int direction=0; bool down=false,jump=false,pressed=false; };
struct Drop { double x=0,z=0,vx=0,vz=0; int ttl=0; };
enum class Cue { Jump, Hit, Boost, Ring, Crash, Lap, Save, Goal, Splash };
struct Event { Cue cue; Point where; };

struct Run
{
    Course map;
    std::vector<unsigned char> taken, dead, cleared;
    std::vector<Event> events;
    std::array<Drop,24> drops{};
    // On a surface vx means signed tangential speed. In flight vx,vz are world velocities.
    double x=0,z=0,vx=0,vz=0,charge=0,rotation=0,phase=0,tilt=0;
    int ticks=0,score=0,rings=0,lives=3,shield=0,stun=0,chain=0,cooldown=0;
    int loop=-1,entry=0,completed=0,facing=1,buffer=0,grace=0,bonusAt=100;
    bool grounded=true,rolling=false,attack=false,checkpoint=false,won=false;

    #include "HillRun.inl"

    void start(Course course)
    {
        map=std::move(course);
        restart();
    }

#include "MarbleRun.inl"
    void restart()
    {
        Course saved=std::move(map);
        *this=Run{};
        map=std::move(saved);
        resetForge();
        z=map.ground(0);
        if(map.testStart)
        {
            x=respawn=map.spawn.x;z=respawnZ=map.spawn.z;grounded=false;
            if(map.jungle)
            {
                miniCleared=x>=map.second;
                if(x>map.beacon+180) raidEnd=0;
                chase=int(std::clamp((x-map.runway())/5.73,0.,1800.));
            }
        }
        taken.resize(map.trail.size());
        fernDrop.resize(map.swings.size());
        for(size_t i=0;i<map.fernModes.size();++i)if(map.fernModes[i]==16)fernDrop[i]=176;
        trigger.assign(map.decks.size(),-1);
        bump.assign(map.boxes.size(),-1);
        sag.resize(map.decks.size());
        opened.resize(map.boxes.size());
        for(size_t i=0;i<map.foes.size();++i)
            patrols.push_back({map.guards[i],map.foes[i].z,map.foes[i].direction,0,0,0,map.foes[i].kind==Kind::Ambush || map.foes[i].kind==Kind::Missile});
        dead.resize(map.guards.size());
        cleared.resize(map.loops.size());
    }

    Point center(double height=17) const
    {
        return {x-height*std::sin(tilt),z+height*std::cos(tilt)};
    }

    Point guard(size_t i) const
    {
        if(map.hill()) return {patrols[i].x,patrols[i].z};
        double gx=map.guards[i]+54*std::sin(ticks*.032+i);
        return {gx,map.ground(gx)+19+4*std::sin(ticks*.07+i)};
    }

    void damage()
    {
        if(invincible) return;
        corkIndex=-1;wallRun=0;swing=passageIndex=vineIndex=-1; element=0; airSkill=false;
        events.push_back({Cue::Hit,center()});
        if(barrier) {barrier=false;shield=120;stun=25;grounded=attack=rolling=false;support=loop=-1;vx=vx<0?2:-2;vz=4;return;}
        support=chuteIndex=-1;
        bankSlip=launchTime=0;
        shots.clear();
        if(!rings)
        {
            if(--lives==0) { restart(); return; }
            pitCleared=false;chase=map.jungle && respawn>map.runway()?1800:0;raidTime=raidHits=raidDelay=0;
            x=respawn || map.testStart ? respawn : checkpoint ? map.beacon : 0;
            std::fill(taken.begin(),taken.end(),0);
            resetForge();
            std::fill(trigger.begin(),trigger.end(),-1);
            std::fill(bump.begin(),bump.end(),-1);
            arenaTime=hitDelay=defeat=pickupTicks=shoes=0;bossX=96;
            health=8;
            z=respawn || map.testStart ? respawnZ : map.ground(x);
            vx=vz=charge=tilt=0;
            grounded=true;
            rolling=attack=false;
            shield=120;
            loop=-1;
            stun=grace=buffer=0;
            drops={};
            return;
        }
        for(int i=0;i<std::min(rings,24);++i)
        {
            double a=.28+(i%12)*.232;
            double speed=i<12 ? 4.8 : 3.2;
            drops[i]={x,z+16,speed*std::cos(a),speed*std::sin(a),260};
        }
        rings=0;
        shield=120;
        stun=25;
        grounded=attack=rolling=false;
        loop=-1;
        charge=tilt=0;
        vx=vx<0 ? 2 : -2;
        vz=4;
    }

    // Conserve tangential momentum and launch along the inward surface normal.
    void detach(double impulse)
    {
        double a=tilt;
        Point p=center();
        x=p.x;
        z=p.z-17;
        vz=vx*std::sin(a)+impulse*std::cos(a);
        vx=vx*std::cos(a)-impulse*std::sin(a);
        attack=impulse>0 || rolling;
        grounded=rolling=false;
        tilt=0;
        loop=-1;
        grace=buffer=0;
        if(impulse>0) events.push_back({Cue::Jump,p});
    }

    Loop::Route activeLead{};
    double routeDistance=0;
    void followLoop(const Loop& ring){
        const auto& route=activeLead;
        double arcLength=ring.radius*route.sweep();
        double distance=routeDistance-route.approach;
        Point foot;
        if(distance<0){
            tilt=route.start;foot=ring.lead(route,false,-distance);
        }else if(distance<arcLength){
            tilt=route.start+route.direction*distance/ring.radius;
            foot=map.arc(ring,tilt);
        }else{
            tilt=route.finish;foot=ring.lead(route,true,std::min(distance-arcLength,route.runout));
        }
        x=foot.x;z=foot.z;
        if(distance>=arcLength+route.runout){
            if(!cleared[loop]){cleared[loop]=1;++completed;events.push_back({Cue::Lap,{x,z+18}});}
            loop=-1;cooldown=10;grounded=false;
            // Attach to a matching surface before its leading edge can
            // catch the runner on the frame after leaving the lead.
            if(std::abs(std::cos(tilt))>.5){
                for(size_t j=0;j<map.decks.size();++j){
                    const auto& deck=map.decks[j];
                    if(!deck.terrain() || x<deck.left || x>deck.right)continue;
                    double height=deckTop(j,x);
                    double slope=std::atan2(deck.b-deck.a,deck.right-deck.left);
                    if(std::abs(height-z)>4 || std::cos(slope-tilt)<.8)continue;
                    grounded=true;support=int(j);z=height;tilt=slope;vz=0;grace=0;return;
                }
            }
            vz=vx*std::sin(tilt);vx*=std::cos(tilt);
            if(std::abs(vz)<.001){vz=0;grounded=true;}
            tilt=0;grace=0;
        }
    }

    void onLoop(Input in)
    {
        auto l=map.loops[loop];
        if(buffer) { detach(6.5); return; }
        if(l.count){
            double speed=std::max(4.,std::abs(vx)-entry*.21875*std::sin(tilt)-.009);
            vx=entry*speed;routeDistance+=speed;rotation+=vx*3.4;
            followLoop(l);return;
        }
        // Two half-steps reduce energy drift at high speed. Negative normal force means separation.
        for(int step=0;step<2;++step)
        {
            double drag=.009+(vx*in.direction<0 ? .14 : 0.);
            vx-=std::clamp(vx,-drag*.5,drag*.5);
            vx-=.109375*std::sin(phase);
            phase+=.5*vx/l.radius;
            rotation+=vx*1.7;
            if(phase<=0 || phase>=tau)
            {
                bool full=entry>0 ? phase>=tau : phase<=0;
                x=l.x+(phase>=tau ? phase-tau : phase)*l.radius;
                z=map.hill()?l.elevation:map.ground(x);
                if(full && !cleared[loop])
                {
                    cleared[loop]=1;
                    ++completed;
                    if(!map.hill()) score+=500;
                    events.push_back({Cue::Lap,{x,z+18}});
                }
                loop=-1;
                tilt=phase=0;
                cooldown=10;
                return;
            }
            auto p=map.arc(l,phase);
            x=p.x;
            z=p.z;
            tilt=phase;
            if(vx*vx/l.radius+.21875*std::cos(phase)<0 || (std::abs(vx)<.35 && std::cos(phase)<.2))
            {
                detach(0);
                return;
            }
        }
    }

    void air(Input in)
    {
        if(grace && buffer) detach(6.5);
        if(vx*in.direction<6) vx+=in.direction*.09375;
        if(!in.jump && attack && vz>4) vz=4;
        double before=z;
        x=std::clamp(x+vx,-100.,map.finish);
        z+=vz;
        vz=std::max(-16.,vz-.21875);
        double floor=map.ground(x);
        for(auto s:map.shelves)
            if(x>=s.left && x<=s.right && before>=s.z && vz<=0) floor=std::max(floor,s.z);
        if(z<=floor)
        {
            tilt=floor>map.ground(x)+.1 ? 0 : map.angle(x);
            if(tilt*vx>=0) vx=std::clamp(vx+vz*std::sin(tilt)*.45,-17.,17.);
            z=floor;
            vz=0;
            grounded=true;
            rolling=in.down && std::abs(vx)>.6;
            attack=false;
        }
        rotation+=vx*3.4;
    }

    void move(Input in)
    {
        if(buffer) --buffer;
        if(in.pressed) buffer=6;
        if(grace) --grace;
        if(in.direction) facing=in.direction;
        if(map.hill()) { hillStep(in);return; }
        if(loop>=0) { onLoop(in); return; }
        if(!grounded) { air(in); return; }
        chain=0;
        if(in.down && std::abs(vx)<.6 && (in.pressed || charge>0))
        {
            vx=0;
            charge=std::min(5.,charge*.995+(in.pressed ? 1.5 : 0.));
            rotation+=24*charge*facing;
            buffer=0;
            return;
        }
        if(charge>0)
        {
            vx=facing*(7+charge);
            charge=0;
            rolling=true;
            events.push_back({Cue::Boost,center()});
        }
        if(in.down && std::abs(vx)>2.5) rolling=true;
        if(std::abs(vx)<.5) rolling=false;
        double slope=std::sin(tilt);
        vx-=slope*(rolling ? (vx*slope<0 ? .31 : .08) : .125);
        if(rolling || !in.direction)
        {
            double drag=(rolling ? .0234375 : .046875)+(rolling && vx*in.direction<0 ? .125 : 0);
            vx-=std::clamp(vx,-drag,drag);
        }
        else if(vx*in.direction<6)
            vx+=in.direction*(vx*in.direction<0 ? .5 : .046875);
        else if(std::abs(vx)>6.1 && std::abs(slope)<.02) vx-=in.direction*.018;
        vx=std::clamp(vx,-17.,17.);
        if(buffer) { detach(6.5); air(in); return; }
        double old=x;
        x=std::clamp(x+vx*std::cos(tilt),-100.,map.finish);
        if(x<=-100) vx=std::max(0.,vx);
        rotation+=vx*3.4;
        if(z>map.ground(old)+.1)
        {
            for(auto s:map.shelves)
                if(std::abs(s.z-z)<.1 && x>=s.left && x<=s.right) return;
            grounded=false;
            grace=6;
            return;
        }
        z=map.ground(x);
        tilt=map.angle(x);
        if(cooldown) return;
        for(double pad:map.pads)
            if(!in.down && std::abs(pad-x)<16)
            {
                grounded=rolling=attack=false;
                vz=11.4;
                tilt=0;
                cooldown=30;
                events.push_back({Cue::Jump,center()});
                return;
            }
        for(double boost:map.boosts)
            if(std::abs(boost-x)<18 && vx>0)
            {
                vx=16.5;
                cooldown=6;
                events.push_back({Cue::Boost,center()});
                break;
            }
        for(size_t i=0;i<map.loops.size();++i)
        {
            auto l=map.loops[i];
            if((old<l.x && x>=l.x) || (old>l.x && x<=l.x))
            {
                loop=int(i);
                entry=vx>0 ? 1 : -1;
                phase=tilt=(entry>0 ? 0 : tau)+(x-l.x)/l.radius;
                auto p=map.arc(l,phase);
                x=p.x;
                z=p.z;
                break;
            }
        }
    }

    Point lastSpeed{},drift{},driftRate{};
    void step(Input in)
    {
        events.clear();
        if(won) return;
        // Damped liquid displacement in the player's accelerating frame.
        auto slosh=[](double speed,double& last,double& offset,double& rate){
            rate=.81*rate-.085*offset-.036*(speed-last);
            offset=std::clamp(offset+rate,-.84,.84);
            last=speed;
        };
        slosh(vx,lastSpeed.x,drift.x,driftRate.x);
        slosh(vz,lastSpeed.z,drift.z,driftRate.z);
        ++ticks;
        if(shield) --shield;
        if(invincible) --invincible;
        if(shoes) --shoes;
        if(pickupTicks) --pickupTicks;
        if(cooldown) --cooldown;
        if(stun) { --stun; in={}; }
        bool wet=submerged();
        const double fromX=x,fromZ=z;
        stepForge(in);
        move(in);
        bool fatal=z<=map.deathY;
        for(auto box:map.hazards){
            double first=0,last=1;
            auto sweep=[&](double startAt,double distance,double lo,double hi){
                if(!distance)return startAt>=lo && startAt<=hi;
                double a=(lo-startAt)/distance,b=(hi-startAt)/distance;
                first=std::max(first,std::min(a,b));last=std::min(last,std::max(a,b));
                return first<=last;
            };
            if(sweep(fromX,x-fromX,box.left-8,box.right+8) &&
               sweep(fromZ,z-fromZ,box.bottom-(rolling||attack?28:38),box.top)){fatal=true;break;}
        }
        if(fatal){rings=invincible=0;barrier=false;damage();return;}
        if((map.jungle || !map.pools.empty()) && passageIndex<0 && wet!=submerged() && waterAt(x)>-9999)
            events.push_back({Cue::Splash,{x,waterAt(x)}});
        Point p=center();
        if(map.hill()) { encounters(p); if(chuteIndex>=0 || !ticks) return; p=center(); }
        if(!checkpoint && x>=map.beacon)
        {
            checkpoint=true;
            if(map.hill() && respawn<map.beacon) { respawn=map.beacon; respawnZ=map.ground(respawn); }
            events.push_back({Cue::Save,p});
        }
        auto it=std::lower_bound(map.trail.begin(),map.trail.end(),p.x-(element==8?92:24),
            [](Point a,double at){return a.x<at;});
        for(;it!=map.trail.end() && it->x<=p.x+(element==8?92:24);++it)
        {
            auto i=it-map.trail.begin();
            if(element==8 && !taken[i] && std::hypot(p.x-it->x,p.z-it->z)<92)
            {
                taken[i]=1; ++rings; events.push_back({Cue::Ring,*it}); continue;
            }
            if(taken[i] || (map.hill() ? !touches(*it,6,6) : std::hypot(p.x-it->x,p.z-it->z)>=24)) continue;
            taken[i]=1;
            ++rings;
            events.push_back({Cue::Ring,*it});
        }
        if(passageIndex>=0) return;
        for(auto& d:drops)
        {
            if(!d.ttl) continue;
            --d.ttl;
            d.x+=d.vx;
            d.z+=d.vz;
            d.vz-=.12;
            double floor=map.lane(d.x,d.z)+8;
            if(d.z<floor) { d.z=floor; d.vz=std::abs(d.vz)*.74; }
            if(d.ttl<220 && std::hypot(p.x-d.x,p.z-d.z)<22)
            {
                ++rings;
                d.ttl=0;
                events.push_back({Cue::Ring,{d.x,d.z}});
            }
        }
        if(rings>=bonusAt && (!map.hill() || bonusAt<=200)) { ++lives; bonusAt+=100; }
        for(size_t i=0;i<dead.size();++i)
        {
            if(dead[i] || (map.hill() ? (!patrols[i].active || patrols[i].hidden) : std::abs(map.guards[i]-p.x)>130)) continue;
            if(map.hill() && (map.foes[i].kind==Kind::Missile || map.foes[i].kind==Kind::Ambush)
               && patrols[i].reveal()<1) continue;
            Point g=guard(i);
            if(map.hill() ? !hitsFoe(i) : std::hypot(p.x-g.x,p.z-g.z)>=30) continue;
            if(map.jungle && map.foes[i].kind==Kind::Electric && (x-g.x)*patrols[i].direction<9)
            {
                if(!shield) {damage();return;}
                continue;
            }
            if(map.hill() && map.foes[i].kind==Kind::Caterpillar && !invincible && wormSpikes(i))
            {
                if(!shield){damage();return;}
                continue;
            }
            if(attack || rolling || charge>0 || invincible)
            {
                dead[i]=1;
                if(map.hill())
                {
                    score+=combo(++chain);
                    if(!invincible) vz=vz>0 ? vz-1 : p.z>=g.z ? -vz : vz+1;
                }
                else {score+=100<<std::min(3,chain++);if(!grounded) vz=std::max(4.,-vz);}
                events.push_back({Cue::Crash,g});
            }
            else if(!shield) { damage(); return; }
        }
        if(map.goalMode ? (poleReady() && std::abs(x-map.goal.x)<18 && z>=map.goal.z-32 && z<=map.goal.z+96) : map.jungle ? (goalVisible() && std::abs(x-map.finish)<25 && grounded && std::abs(z-map.ground(map.finish))<6) : (x>=map.finish && (!map.hill() || map.workshop || !health)))
        {
            won=true;
            score+=100*rings+(map.hill()?timeBonus(ticks):std::max(0,6000-50*(ticks/60)));
            events.push_back({Cue::Goal,p});
        }
    }
};
}
