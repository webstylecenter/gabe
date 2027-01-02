// Jungle mechanisms, advanced once per 60 Hz simulation frame.
bool pitCleared=false;
int swing=-1,drainTick=-1,raidHits=0,raidDelay=0,raidEnd=-1,raidTime=0;
int chase=0,blastTick=-100,wallRun=0;
double blastX=0;
unsigned megaMask=0;
bool holdingDown=false;
double drainage() const { return drainTick<0?0:std::clamp((ticks-drainTick)/105.,0.,1.); }
double waterAt(double at) const {
    double surface=map.waterLevel(at,drainage());
    for(auto pool:map.pools)
        if(at>=pool.left && at<pool.right && z+16>=pool.bottom)
            surface=std::max(surface,pool.surface);
    return surface;
}
bool submerged() const {return (map.jungle || !map.pools.empty()) && z+16<waterAt(x);}
bool bridgeLost() const {return map.jungle && !mini() && arenaTime>=204;}
bool goalVisible() const {return map.jungle && miniCleared && !health && defeat>=90;}
bool raid() const {return map.jungle && raidTime && raidEnd<0;}
Point raider() const
{
    return {map.beacon+76+70*std::cos(raidTime*.035),
        map.ground(map.beacon)+78+14*std::sin(raidTime*.04)+std::max(0,70-raidTime)*2+std::max(0,ticks-raidEnd)*double(raidEnd>=0)*3};
}
std::vector<int> fernDrop;
int fernMode(size_t i) const {return i<map.fernModes.size()?map.fernModes[i]:-1;}
void pullFern(size_t i){
    const auto anchor=map.swings[i];
    for(size_t j=0;j<map.decks.size();++j){
        const auto& d=map.decks[j];
        // Channel numbers are reused in distant rooms of the same act.
        if((d.type==MineGate || d.type==MineHatch) && d.cycleTicks==fernMode(i) &&
           d.left<=anchor.x && anchor.x<=d.right && d.a<anchor.z && trigger[j]<0){
            trigger[j]=ticks;
            events.push_back({Cue::Crash,{anchor.x,d.a}});
        }
    }
}
double swingAngle(size_t i) const {return 1.13*std::sin(ticks*.032+i*1.7);}
Point grip(size_t i) const
{
    auto a=map.swings[i];
    if(fernMode(i)>=0)return {a.x,a.z-131-fernDrop[i]};
    return {a.x+152*std::sin(swingAngle(i)),a.z-152*std::cos(swingAngle(i))};
}
// The return bend carries a fast leftward roll up the face and out to the right.
Point bend(double u) const
{
    double h=map.ground(18112);
    if(u<.2) return {18112-80*std::sin(u*tau*1.25),h+80*(1-std::cos(u*tau*1.25))};
    if(u<.8) return {18032,h+80+(-250-h)*(u-.2)/.6};
    return {18112-80*std::cos((u-.8)*tau*1.25),-170+80*std::sin((u-.8)*tau*1.25)};
}
bool rideBend()
{
    if(!wallRun) return false;
    auto p=bend(wallRun/60.);
    tilt=std::atan2(p.z-z,p.x-x);
    x=p.x;z=p.z;rotation+=32;rolling=true;vx=vz=0;support=-1;
    if(++wallRun>60) {wallRun=0;vx=8;tilt=0;grounded=false;vz=1.5;}
    return true;
}
bool swingStep(Input in)
{
    for(size_t i=0;i<map.fernModes.size();++i)if(fernMode(i)>=0){
        bool lower=(swing==int(i))!=(fernMode(i)==16);
        fernDrop[i]=std::clamp(fernDrop[i]+(lower?2:-2),0,176);
    }
    if(swing<0 && !grounded && !stun && !vineDelay && vineIndex<0 && !in.down)
        for(size_t i=0;i<map.swings.size();++i)
            if(std::hypot(grip(i).x-x,grip(i).z-z-36)<23) {
                swing=int(i);
                if(fernMode(i)>=0)pullFern(i);
                break;
            }
    if(swing<0) return false;
    auto p=grip(swing);
    double angle=swingAngle(swing);
    double dx=152*std::cos(angle)*1.13*.032*std::cos(ticks*.032+swing*1.7);
    x=p.x;z=p.z-36;vx=vz=tilt=0;buffer=0;
    attack=grounded=rolling=false;support=-1;
    if(in.pressed || in.down)
    {
        vx=dx+in.direction*(3+4*std::abs(std::sin(angle)));
        vz=in.down?0:6.5+std::max(0.,dx*std::tan(angle));
        if(fernMode(swing)>=0){
            vx=in.direction*2.;vz=in.down?0:3.5;
        }
        attack=!in.down;vineDelay=fernMode(swing)>=0?60:24;swing=-1;
        events.push_back({Cue::Jump,center()});
    }
    return true;
}
bool hiddenDeck(size_t i) const
{
    auto& d=map.decks[i];
    if(d.type==MineHatch || d.type==MineGate)return age(i)>=0;
    if(!d.present(ticks)) return true;
    if(d.type==FloodGate) return drainTick>=0;
    if(map.jungle && d.type==1 && std::abs(d.left-map.bridgeX)<90) return bridgeLost();
    return false;
}
void breakDevice(size_t i)
{
    if(map.decks[i].type==PitStone) pitCleared=true;
    trigger[i]=ticks;
    if(support==int(i)) {grounded=false;support=-1;}
    events.push_back({Cue::Crash,center()});
}
double jungleFloor(double at) const
{
    if(map.pit(at)) return at<6000?-360:-298;
    if(at>=7824 && at<7920 && z<-160) return -298;
    if(at>map.finish+128 || (at>=map.bridgeX-80 && at<map.bridgeX+80)) return -640;
    return map.ground(at);
}
void islandEvents()
{
    for(size_t i=0;i<map.largeRings.size();++i)
        if(!(megaMask&(1u<<i)) && touches(map.largeRings[i],24,24))
        {
            megaMask|=1u<<i;score+=50;events.push_back({Cue::Ring,map.largeRings[i]});
        }
    if(!map.jungle) return;
    if(drainTick<0) for(auto p:map.switches)
        if(std::abs(x-p.x)<23 && std::abs(z-p.z)<18 && vz<=0)
        {drainTick=ticks;events.push_back({Cue::Save,p});break;}
    if(map.springMonitor>=0 && size_t(map.springMonitor)<opened.size() && opened[map.springMonitor] && !cooldown &&
       std::abs(x-5416)<19 && z<-335 && vz<=0)
    {
        grounded=attack=false;support=-1;vz=12;cooldown=22;events.push_back({Cue::Jump,center()});
    }
    if(z<-266 && x>7968 && x<8032 && vz<=0 && !cooldown)
    {
        grounded=attack=false;support=-1;vz=13;vx=0;cooldown=25;events.push_back({Cue::Jump,center()});
    }
    if(raidEnd<0 && x>=map.beacon-112 && x<map.beacon+270)
    {
        ++raidTime;
        if(raidDelay) --raidDelay;
        if(!raidDelay && (attack || rolling) && touches(raider(),32,24))
        {
            ++raidHits;raidDelay=32;vz=5;grounded=false;attack=true;
            events.push_back({Cue::Crash,raider()});
        }
        if(raidHits>=3)
        {
            raidEnd=ticks;events.push_back({Cue::Boost,raider()});
        }
    }
    if(x>=map.runway() && x<map.bridgeX-120 && chase<1800)
    {
        ++chase;
        if(chase%24==0)
            shots.push_back({{map.runway()+5.73*chase+76,545},0,-4,120,0,-3});
    }
    if(x>map.bridgeX-110 && (bridgeLost() || x>map.finish+128) && z<218)
    {
        rings=shield=invincible=0;barrier=false;damage();
    }
}
