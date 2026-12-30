// Distances for the bends are world-space arc lengths. The hollow tree uses
// the horizontal running distance as its phase, including two turns in depth.
int passageIndex=-1;
double travelled=0;
double treeDepth() const
{
    if(corkIndex>=0)return map.corks[corkIndex].depthAt(x);
    if(passageIndex<0 || !map.passages[passageIndex].spiral) return 0;
    return 37*std::cos(travelled*tau/512.)-37;
}
void ridePassage()
{
    auto& path=map.passages[passageIndex];
    double limit=path.spiral?10.:16.;
    vx=std::min(limit,vx+.09);
    travelled=std::min(path.distance.back(),travelled+vx);
    auto p=path.sample(travelled);
    auto q=path.sample(travelled+2);
    x=p.x; z=p.z; vz=0;
    tilt=path.spiral?0:std::atan2(q.z-p.z,q.x-p.x);
    rotation+=vx*3.4; buffer=0;grace=0;
    if(travelled>=path.distance.back())
    {
        passageIndex=-1;
        tilt=0; vx=std::min(vx,12.);
        if(path.spiral)
            for(size_t i=0;i<map.decks.size();++i)
                if(map.decks[i].left==x && map.decks[i].a==z) support=int(i);
    }
}
bool enterPassage(double oldX)
{
    for(size_t i=0;i<map.passages.size();++i)
    {
        auto& path=map.passages[i];
        auto mouth=path.line.front();
        if(x<mouth.x || oldX>mouth.x || vx<=0) continue;
        if(path.spiral && z>mouth.z+244) continue;
        if(z>mouth.z+12 || vz>0)
        {
            // The lip is solid above the opening. Land on the approach.
            x=mouth.x-.01;
            return false;
        }
        passageIndex=int(i); travelled=0;
        x=mouth.x; z=mouth.z; vx=std::clamp(vx,6.,12.);
        grounded=true; rolling=!path.spiral; attack=false;
        support=loop=vineIndex=-1; vz=tilt=charge=0;buffer=0;
        events.push_back({Cue::Boost,center()});
        return true;
    }
    return false;
}

// Boss positions use feet coordinates on the two independent arena floors.
double arenaCenter() const { return mini()?map.second-256:map.finish; }
int waterPhase() const { return arenaTime<120?-1:(arenaTime-120)%288; }
bool behindWater() const { return !mini() && (waterPhase()<0 || waterPhase()>=160); }
bool canHitShip() const
{
    if(!map.jungle) return true;
    if(mini()) return arenaTime>36;
    return waterPhase()>=24 && waterPhase()<144;
}
int firePhase() const { return (std::max(0,arenaTime-36))%416; }
int fireSide() const { return (std::max(0,arenaTime-36)/416)%2 ? -1:1; }
double flameReach() const
{
    int t=firePhase()-146;
    return !mini() || !health || t<0 || t>=56 ? 0 : std::min({100.,(t+1)*9.,(56-t)*9.});
}
Point islandShip() const
{
    double mid=arenaCenter(),base=map.ground(mid);
    if(mini())
    {
        int f=firePhase();
        double dx=61-std::clamp(f-314,0,102)*122./102;
        double h=151-std::clamp(f,0,96)+std::clamp(f-202,0,96);
        return {mid+fireSide()*dx,base+h+std::max(0,36-arenaTime)*2+defeat*1.3};
    }
    // Alternate banks and heights; spend 128 ticks moving under the curtain.
    constexpr Point ports[]={{138,41},{-138,110},{138,110},{-138,41}};
    int cycle=std::max(0,arenaTime-120)/288;
    auto a=ports[cycle%4],b=ports[(cycle+1)%4];
    double u=std::max(0,waterPhase()-160)/128.;
    return {mid+a.x+(b.x-a.x)*u,base+a.z+(b.z-a.z)*u+4*std::sin(arenaTime*.06)+defeat*1.6};
}
bool bombing() const { return map.jungle && chase>0 && chase<1800 && x<map.bridgeX-300; }
void islandAttack()
{
    if(mini())
    {
        double reach=flameReach();
        auto b=islandShip();
        if(reach && !shield && !invincible && element!=7 &&
           touches({b.x-fireSide()*(36+reach*.5),b.z-8},reach*.5,9))
            damage();
    }
    else if(waterPhase()==84)
    {
        Point b=islandShip();
        bool high=b.z>map.ground(map.finish)+70;
        shots.push_back({b,high?0.:(b.x>map.finish?-4.:4.),high?-5.:0.,110,0,-2});
        if(arenaTime==204) events.push_back({Cue::Crash,{map.bridgeX,b.z-40}});
    }
}
