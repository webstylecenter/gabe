// Additional fixed-step simulation for the continuous course.
bool skid=false;
#if !defined(WITH_EDITOR) || WITH_EDITOR
// Each sampled command spans eight fixed simulation steps. Only player
// inputs are replayed, never world positions or enemy state.
void replayCommand(int a,int frame)
{
    int dir=a==0 ? 0 : (a==2 || a==6 || a==7 ? -1 : 1);
    bool jump=a==3 || a==5 || a==6;
    step({dir,a==4 || a==7,jump && a!=5,frame==0 && jump && grounded});
}
#endif
int vineIndex=-1, vineDelay=0, element=0;
bool airSkill=false, miniCleared=false;
bool mini() const { return map.jungle && !miniCleared && x<map.second; }
double arenaEnd() const { return map.jungle ? arenaCenter()+352 : map.finish; }

int bankSlip=0,returnRoll=0;
int launchTime=0, springIndex=-1, springTick=-100;
struct Shot { Point p; double dx,dz; int life; int delay=0,owner=-1; };
std::vector<Shot> shots;
std::vector<unsigned char> opened;
std::vector<double> sag;
int chuteIndex=-1,corkIndex=-1;
double chuteU=0;
Point chuteAhead(double distance) const
{
    auto t=map.tunnels[chuteIndex];
    double u=std::min((t.right-t.left)/256.,chuteU+distance/480.);
    return Course::chute(t.left,t.z,u);
}
int support=-1,health=8,hitDelay=0,arenaTime=0;
double respawn=0,respawnZ=0;
bool underground() const
{
    if((passageIndex>=0 && !map.passages[passageIndex].spiral) || chuteIndex>=0 || map.climbing(x)) return true;
    for(auto cave:map.grottoes)
        if(x>=cave.left && x<=cave.right && z+24<cave.z) return true;
    for(auto t:map.tunnels)
        if(x>=t.left && x<=t.right && z<map.ground(x)+108) return true;
    return false;
}
// US BOSS1. Coordinates are relative to the capsule so the three acts
// can share one world origin. Positive vertical speed points up in Gale.
int defeat=0,invincible=0,shoes=0,pickupTicks=0;
bool barrier=false;
double bossX=96;
#include "IslandDevices.inl"
#include "IslandRun.inl"
Point craft() const
{
    int t=arenaTime;
    if(map.jungle) return islandShip();
    double h=416-std::min(t,184)+.25*std::clamp(t-184,0,96);
    h-=std::floor(4*std::sin(tau*(t-1)/128.));
    if(defeat>180)
    {
        double a=std::min(37,defeat-180),b=std::clamp(defeat-218,0,47);
        h+=(-3*a*(a+1)+b*(b+1))/64.+std::max(0,defeat-274)*.25;
    }
    return {map.finish-352+bossX+4*std::max(0,defeat-274),h};
}
void flyBoss()
{
    ++arenaTime;
    if(arenaTime<=280) bossX=96-std::max(0,arenaTime-184);
    else if(arenaTime>400)
    {
        int t=arenaTime-400;
        bossX=-.25*std::min(127,t);
        if(t>=128)
        {
            int u=(t-128)%256;
            bossX+=std::clamp(u-64,0,63)-std::clamp(u-192,0,63);
        }
    }
}
Point chainPoint(int length) const
{
    auto p=craft();
    int n=std::max(0,arenaTime-400)%256;
    int u=n%128;
    int angle=0x4080+(n<128 ? 0 : 512)+(n<128 ? 1 : -1)*(4*u*(u+1)-512*u);
    double a=tau*(angle>>8)/256.;
    int len=std::clamp(arenaTime-280,0,length);
    return {p.x+std::floor(len*std::cos(a)),p.z-std::clamp(arenaTime-280,0,32)-std::floor(len*std::sin(a))};
}
Point wreckingBall() const { return chainPoint(96); }
bool touches(Point target,double w,double h) const
{
    double radius=rolling || attack || charge>0 ? 14. : 19.;
    auto p=center(radius);
    return std::abs(target.x-p.x)<w+8 && std::abs(target.z-p.z)<h+radius-3;
}
bool wormSpikes(size_t i) const
{
    const auto& e=patrols[i];
    return touches({e.x,e.z+8},7,11) || touches({e.x-16*e.direction,e.z+e.tailOffset+8},7,11);
}
bool hitsFoe(size_t i) const
{
    Point p=guard(i);
    switch(map.foes[i].kind)
    {
        case Kind::Bat:return touches(p,10,11);
        case Kind::Caterpillar:{
            const auto& e=patrols[i];
            return wormSpikes(i) || touches({p.x+16*e.direction,p.z+e.headOffset},9,10)
                || touches(p,8,9) || touches({p.x-16*e.direction,p.z+e.tailOffset},8,9);
        }
        case Kind::Wasp:return touches(p,24,12);
        case Kind::Fish:return touches(p,12,16);
        case Kind::Crab:return touches(p,16,16);
        default:return touches(p,20,patrols[i].cruising?8:16);
    }
}
static int combo(int count)
{
    constexpr int points[]={100,200,500,1000};
    return count>=16?10000:points[std::min(count-1,3)];
}
static int timeBonus(int frames)
{
    constexpr int table[]={5000,5000,1000,500,400,400,300,300,200,200,200,200,100,100,100,100,50,50,50,50,0};
    return 10*table[std::min(frames/900,20)];
}
std::vector<int> trigger,bump;
int age(size_t i) const { return trigger[i]<0 ? -1 : ticks-trigger[i]; }
double boxRise(size_t i) const
{
    if(bump[i]<0) return 0;
    double t=ticks-bump[i];
    return std::max(0.,t*(4-.125*t));
}
int fallTime(size_t i,double at) const
{
    auto d=map.decks[i];
    int t=age(i);
    if(map.jungle || map.workshop)
    {
        if(hiddenDeck(i)) return 120;
        if(t>=0 && (d.type==StepRock || d.type==DiveRock || d.type==RollFloor || d.type==DashGate || d.type==PitStone)) return t;
        if(d.fracture)return t<0?-1:t-52-d.fallDelay;
        if(d.type==FragileLip && d.radius!=0)
        {
            int slice=std::clamp(int((at-d.left)/16),0,d.pieces()-1);
            return t<0?-1:t-60-(d.radius<0?d.pieces()-1-slice:slice);
        }
        if(d.type==RopeBridge || d.type==FragileLip)
            return t<0?-1:t-5-int((at-d.left)/12);
    }
    if(d.type==5) return t-30;
    if(d.type==7)
    {
        int j=std::clamp(int((at-d.left)/16),0,d.pieces()-1);
        if(d.radius>=0) j=d.pieces()-1-j;
        return t-7-2*(15-2*j);
    }
    return d.type==9 ? t : -1;
}
double deckTop(size_t i,double at) const
{
    auto d=map.decks[i];
    double h=d.height(at-d.shift(ticks),ticks,sag[i]);
    if(d.type==5) h-=std::clamp(age(i),0,8);
    double t=std::clamp(fallTime(i,at),0,100);
    return h-.109375*t*t;
}
struct Patrol
{
    double x,z;
    int direction=-1,rest=0,reload=0,steps=0;
    bool hidden=false;
    Point previous{};
    bool active=false;
    double dropSpeed=0;
    bool cruising=false;
    double headOffset=0,tailOffset=0,targetZ=0;
    double reveal() const { return std::clamp(steps/24.,0.,1.); }
};
std::vector<Patrol> patrols;
void patrol()
{
    for(size_t i=0;i<patrols.size();++i)
    {
        if(dead[i]) continue;
        auto& e=patrols[i];
        e.previous={e.x,e.z};
        auto home=map.guards[i];
        auto spec=map.foes[i];
        Kind kind=spec.kind;
        if(kind==Kind::Bat)
        {
            e.active=true;
            const double speed=std::max(.5,spec.speed);
            if(!e.steps){
                if(e.rest){--e.rest;continue;}
                if((ticks+i)%8==0 && std::abs(x-home)<128 && z+16<e.z && z+16>e.z-128){
                    e.steps=1;e.targetZ=std::min(e.z,z+32);e.direction=x<home?-1:1;
                }
            }else if(e.steps==1){
                e.dropSpeed=std::min(e.dropSpeed+.094,4.);
                e.z=std::max(e.z-e.dropSpeed,e.targetZ);
                if(e.z<=e.targetZ){e.steps=2;e.direction=x<e.x?-1:1;}
            }else if(e.steps==2){
                e.x+=e.direction*speed*1.6;
                if(std::abs(x-e.x)>128 || std::abs(home-e.x)>158)e.steps=3;
            }else{
                e.z=std::min(spec.z,e.z+2.);
                e.direction=e.x<home?1:-1;
                e.x+=std::clamp(home-e.x,-2.,2.);
                if(e.z==spec.z && e.x==home){e.steps=0;e.rest=60;e.dropSpeed=0;}
            }
            continue;
        }
        if(kind==Kind::Caterpillar)
        {
            auto surface=[&](double pos,double ref){
                double best=map.blocks?-1e8:map.ground(pos);
                for(size_t j=0;j<map.decks.size();++j){
                    const auto& d=map.decks[j];
                    double at=pos-d.shift(ticks);
                    if(at<d.left || at>d.right || fallTime(j,pos)>=0)continue;
                    double h=deckTop(j,pos);
                    if(std::abs(h-ref)<std::abs(best-ref))best=h;
                }
                return best;
            };
            auto place=[&](double pos,bool spawn){
                double mid=surface(pos,e.z-9);
                if(mid<-8192 || (!spawn && std::abs(mid+9-e.z)>10))return false;
                double left=surface(pos-16,mid),right=surface(pos+16,mid);
                if(std::max(std::abs(left-mid),std::abs(right-mid))>9)return false;
                e.x=pos;e.z=mid+9;
                e.headOffset=(e.direction<0?left:right)-mid;
                e.tailOffset=(e.direction<0?right:left)-mid;
                return true;
            };
            if(!e.active || !place(e.x,false)){
                e.active=false;
                for(int n=0;n<=48 && !e.active;++n)e.active=place(home-n,true)||place(home+n,true);
                e.hidden=!e.active;
            }else{
                double pos=e.x+e.direction*spec.speed;
                if((spec.range>0 && std::abs(pos-home)>spec.range) || !place(pos,false)){
                    e.direction=-e.direction;std::swap(e.headOffset,e.tailOffset);
                }
            }
            continue;
        }
        if(spec.motion)
        {
            e.hidden=false;e.active=true;
            if(spec.motion==1 || std::abs(x-e.x)>900) continue;
            double pos=e.x+e.direction*spec.speed;
            bool bounce=spec.motion==3 || spec.motion==4;
            if(bounce && std::abs(pos-home)>=spec.range)
            {
                pos=home+e.direction*spec.range;e.direction=-e.direction;
            }
            if(spec.motion==3)
            {
                double floor=map.lane(pos,e.z-16);
                for(size_t j=0;j<map.decks.size();++j)
                {
                    auto& surface=map.decks[j];
                    double at=pos-surface.shift(ticks);
                    if(at<surface.left || at>surface.right || fallTime(j,pos)>=0)continue;
                    double height=deckTop(j,pos);
                    if(std::abs(height+16-e.z)<std::abs(floor+16-e.z)) floor=height;
                }
                if(std::abs(floor+16-e.z)>28) {e.direction=-e.direction;continue;}
                e.z=floor+16;
            }
            e.x=pos;continue;
        }
        double dx=x-e.x;
        // Start the patrol when its lane approaches the recorded viewport.
        // Keep it alive beyond the edge so a turn cannot reset its phase.
        if(!e.active && std::abs(x-home)<=(kind==Kind::Fish ? 336 : 264) && std::abs(z-map.foes[i].z)<=(kind==Kind::Fish?288:215))
        {
            e.active=true;
            if(kind==Kind::Crab || kind==Kind::Crawler)
            {
                // Spawn coordinates are object centres, not floor samples.
                double foot=e.z-16, spawnFloor=map.ground(home);
                for(size_t j=0;j<map.decks.size();++j)
                {
                    auto d=map.decks[j];
                    if(home<d.left || home>d.right || fallTime(j,home)>=0) continue;
                    double surface=deckTop(j,home);
                    if(std::abs(surface-foot)<std::abs(spawnFloor-foot)) spawnFloor=surface;
                }
                if(std::abs(spawnFloor-foot)<=48) e.previous.z=e.z=spawnFloor+16;
            }
        }
        if(!e.active || (std::abs(x-home)>480 && std::abs(dx)>320) || std::abs(z-map.foes[i].z)>448)
        {
            e={home,map.foes[i].z,map.foes[i].direction,0,0,0,kind==Kind::Ambush || kind==Kind::Missile};
            continue;
        }
        if(kind==Kind::Electric)
        {
            e.x=home+54*std::sin(ticks*.027);
            e.z=map.foes[i].z+12*std::sin(ticks*.054);
            e.direction=std::cos(ticks*.027)>0?1:-1;continue;
        }
        if(kind==Kind::Bloom || kind==Kind::Monkey)
        {
            int volley=(++e.steps)%300;
            if(kind==Kind::Bloom && (volley==1 || volley==32))
                shots.push_back({{home,e.z+15},volley==1?-1.85:1.85,5.4,110,0,-4});
            if(kind==Kind::Monkey && volley%100==36)
                shots.push_back({{home,e.z-18},std::clamp(dx/35.,-1.6,1.6),-1,110,0,-5});
            continue;
        }
        if(kind==Kind::Ambush || kind==Kind::Missile)
        {
            if(!e.steps)
            {
                if(std::abs(dx)>=128) continue;
                e.direction=dx>0 ? 1 : -1;
                e.hidden=false;
            }
            ++e.steps;
            if(kind==Kind::Missile)
            {
                if(e.steps<=60) {e.direction=dx>0?1:-1;continue;}
                if(!e.cruising)
                {
                    double floor=map.ground(e.x)+16;
                    for(auto d:map.decks)
                        if(d.terrain() && e.x>=d.left && e.x<=d.right)
                        {
                            double top=d.height(e.x,0,0)+16;
                            if(top<=e.z+2) floor=std::max(floor,top);
                        }
                    e.dropSpeed=std::min(8.,e.dropSpeed+.21875);
                    e.z-=e.dropSpeed;
                    if(e.z>floor) continue;
                    e.z=floor;
                    e.direction=x>=e.x ? 1 : -1;
                    e.cruising=true;
                }
                e.x+=2.*e.direction;
                double surface=map.ground(e.x)+16;
                if(std::abs(e.z-surface)<14) e.z=surface;
                if(std::abs(e.x-home)>480) e.hidden=true;
            }
            else
            {
                if(e.steps==61) shots.push_back({{e.x+20*e.direction,e.z+8},2.*e.direction,0,120});
                if(e.steps>=140) e.hidden=true;
            }
            continue;
        }
        if(kind==Kind::Fish)
        {
            double t=e.steps;
            e.z=spec.z+t*(7-.046875*(t-1))*(spec.jumpHeight/264.84375);
            if(++e.steps>150) {e.steps=0;e.z=map.foes[i].z;}
            continue;
        }
        if(kind==Kind::Wasp)
        {
            if(map.jungle)
            {
                ++e.steps;
                e.x=home+66*std::sin(e.steps*.033);
                e.z=map.foes[i].z+23*std::sin(e.steps*.072);
                e.direction=x>e.x?1:-1;
                if(e.steps%112==54 && std::abs(dx)<185)
                    shots.push_back({{e.x,e.z-8},2.4*e.direction,-1.7,100});
                continue;
            }
            // HACHI: wind-up, delayed shot and recovery once per pass.
            if(e.rest)
            {
                if(!--e.rest && e.reload==1)
                {
                    e.reload=2; e.rest=60;
                    shots.push_back({{e.x+24*e.direction,e.z-28},2.*e.direction,-2,144,15,int(i)});
                }
                continue;
            }
            if(e.steps++>=127)
            {
                e.direction=-e.direction;e.steps=e.reload=0;e.rest=60;
                continue;
            }
            e.x+=4*e.direction;
            if(!e.reload && std::abs(x-e.x)<96 && std::abs(z-e.z)<144)
            {e.reload=1;e.rest=30;}
            continue;
        }
        if(e.rest)
        {
            if(!--e.rest && kind==Kind::Crab && !e.reload && std::abs(x-e.x)<224)
            {
                for(double dir:{-1.,1.}) shots.push_back({{e.x+dir*16,e.z},dir,4,106});
                e.rest=60;e.reload=1;
            }
            else if(!e.rest) e.reload=0;
            continue;
        }
        double pos=e.x+e.direction*(kind==Kind::Crab?.5:1.);
        double h=map.ground(pos);
        bool wall=false;
        for(size_t k=0;k<map.decks.size();++k)
        {
            auto d=map.decks[k];
            if(pos<d.left || pos>d.right || fallTime(k,pos)>=0) continue;
            double top=deckTop(k,pos);
            if(d.solid() && top>e.z-8 && d.underside(top)<e.z+10) wall=true;
            if((d.solid() || d.terrain() || d.type==1 || d.type==7) && std::abs(top+16-e.z)<16)
                h=std::max(h,top);
        }
        // Reverse before the front wheel passes the lip.
        double toe=pos+(kind==Kind::Crab?16:7)*e.direction;
        bool ledge=std::abs(map.ground(toe)-h)>12;
        if(ledge)
            for(size_t j=0;j<map.decks.size();++j)
            {
                auto d=map.decks[j];
                if(toe<d.left || toe>d.right || fallTime(j,toe)>=0) continue;
                if(std::abs(deckTop(j,toe)-h)<=12) {ledge=false;break;}
            }
        // Check the leading edge, not just the centre, against obstacles.
        for(size_t j=0;j<map.decks.size() && !wall;++j)
        {
            auto d=map.decks[j];
            if(!d.solid() || toe<d.left || toe>d.right || fallTime(j,toe)>=0) continue;
            double top=deckTop(j,toe);
            wall=top>e.z-8 && d.underside(top)<e.z+10;
        }
        if(wall || ledge || std::abs(h+16-e.z)>12 || (kind==Kind::Crab && e.steps>=127))
        {
            e.direction=-e.direction;
            e.rest=60;
            e.steps=0;
        }
        else { e.x=pos;e.z=h+16;++e.steps; }
    }
}
// Resolve the swept leading edge and head against the same slabs that
// HillScene draws. Internal seams in contiguous slopes are not walls.
void solidContacts(double old,double before,bool walk)
{
    double head=rolling || attack ? 28. : 38.;
    auto slab=[&](double left,double right,double top,double bottom,double dy,double dx)
    {
        double half=rolling || attack ? 7. : 9.;
        if(x+half<=left || x-half>=right) return;
        if(before+head<=bottom-dy+.01 && z+head>bottom && vz>=0)
        {
            z=bottom-head;
            vz=std::min(0.,dy);
            return;
        }
        if(std::min(before,z)+head<=bottom+.01 || before>=top-dy-(walk?10.:.1)) return;
        if(old+half<=left-dx+.001 && x>old+dx) { x=left-half;vx=std::min(vx,0.); }
        if(old-half>=right-dx-.001 && x<old+dx) { x=right+half;vx=std::max(vx,0.); }
    };
    for(size_t i=0;i<map.decks.size();++i)
    {
        auto d=map.decks[i];
        if(d.type==0 && walk && support>=0 && map.decks[support].bank() &&
           map.decks[support].right==d.left && x>=old) continue;
        if((map.jungle || map.workshop) && x>=d.left-10 && x<=d.right+10 && age(i)<0)
        {
            bool descending=!walk && vz<=0 && before>=d.a-1 && z<=d.a;
            bool crush=descending && (d.type==PitStone || (holdingDown && (d.type==DiveRock || d.type==StepRock)));
            bool smash=d.type==DashGate && rolling && std::abs(vx)>=4.5 && z<d.a && z+head>d.a-d.depth();
            if(crush || smash || (d.type==RollFloor && x>=d.left && x<d.right && rolling && holdingDown && std::abs(vx)>4 && std::abs(z-d.a)<16))
            {
                breakDevice(i);
                if(d.type==RollFloor || d.type==DiveRock) {vx*=.12;vz=-3;grounded=false;support=-1;}
                continue;
            }
        }
        if(d.type==MineGate && age(i)>=0){
            double rise=std::sin(std::min(1.,age(i)/64.)*tau*.25);
            slab(d.right-16,d.right,d.a+128*rise,d.a-16+16*rise,0,0);
            continue;
        }
        if(d.type==MineCrate){
            double dx=d.shift(ticks),top=deckTop(i,x);
            if(int(i)!=support)slab(d.left+dx,d.right+dx,top,top-64,
                top-d.height(x,ticks-1,0),dx-d.shift(ticks-1));
            continue;
        }
        if(!d.solid() || x<d.left-10 || x>d.right+10 || fallTime(i,x)>=0) continue;
        double h=deckTop(i,x);
        if(d.block()){
            const double half=rolling || attack ? 7. : 9.;
            double l=std::max(x-half,d.left),r=std::min(x+half,d.right);
            if(l>=r)continue;
            // Clip the strip to the body's vertical span. Tapered ends can
            // have zero thickness at the boundary, yet still form a wall.
            double lo=d.left,hi=d.right;
            auto clip=[&](double u,double v){
                if(u<=0 && v<=0){hi=lo;return;}
                if(u>0 && v>0)return;
                double crossing=d.left+(d.right-d.left)*u/(u-v);
                if(u<=0)lo=std::max(lo,crossing);
                else hi=std::min(hi,crossing);
            };
            clip(d.a-before-.01,d.b-before-.01);
            clip(before+head-d.baseAt(d.left)-.01,before+head-d.baseAt(d.right)-.01);
            if(lo<hi && x!=old){
                bool right=x>old;
                double edge=right?lo:hi;
                // Walk across continuous top samples, including the near
                // vertical end of a quarter pipe. Test real steps separately.
                // Bridge sag and rounded endpoints leave small steps.
                // Check the whole overlapping top, not just the low tip
                // of a tall wedge. Airborne side impacts remain solid.
                bool ramp=walk && std::max(d.height(l,0,0),d.height(r,0,0))<=before+10.;
                if(walk && !ramp){
                    int k=int(i),dir=right?1:-1;
                    for(;;){
                        const auto& part=map.decks[k];
                        double edgeX=right?part.left:part.right;
                        if(k==support || (std::abs(edgeX-old)<=half+17 && std::abs((right?part.a:part.b)-before)<.01)){
                            ramp=true;break;
                        }
                        if((edgeX-old)*dir<0)break;
                        k=map.neighbor(k,-dir);
                        if(k<0)break;
                    }
                }
                // A tapered polygon end can lie underneath another floor
                // which continues to the same corner. Check the actual
                // walking surface at the point that would stop the body.
                if(!ramp && walk && support>=0 && map.decks[support].block()){
                    int dir=right?1:-1;
                    for(int k=support;k>=0;k=map.neighbor(k,dir)){
                        const auto& floorPart=map.decks[k];
                        if(edge>=floorPart.left && edge<=floorPart.right){
                            ramp=floorPart.height(edge,0,0)+.01>=d.height(edge,0,0);
                            break;
                        }
                        if((edge-(right?floorPart.right:floorPart.left))*dir<0)break;
                    }
                }
                if(!ramp){
                    if(right && old<=edge && x+half>edge){x=std::min(x,edge-half);vx=0;}
                    if(!right && old>=edge && x-half<edge){x=std::max(x,edge+half);vx=0;}
                }
            }
            l=std::max(x-half,d.left);r=std::min(x+half,d.right);
            if(l+.00001<r){
                double bottom=std::min(d.baseAt(l),d.baseAt(r));
                if(before<=bottom && z+head>bottom && vz>=0){
                    z=bottom-head;vz=0;
                }
            }
            continue;
        }
        if(d.type==9 && rolling && std::abs(vx)>=4.5 && z<h && z+head>h-d.depth() &&
           ((old+7<=d.left && x+7>=d.left) || (old-7>=d.right && x-7<=d.right)))
        {
            trigger[i]=ticks;
            events.push_back({Cue::Crash,{x,z+16}});
            continue;
        }
        if(d.bank() && old>=d.left && old<=d.right && before>=d.height(old,0,0)-1) continue;
        if(d.type>=MarblePillar && int(i)==support)continue;
        slab(d.left,d.right,h,d.underside(h),d.type>=MarblePillar ? d.deltaZ : d.type==12 ? h-d.height(x,ticks-1,0) : 0,0);
    }
    for(auto bumper:map.bumpers)
        if(old<=bumper.x-8 && x>bumper.x-8 && z<bumper.z+29 && z+head>bumper.z)
        {
            x=bumper.x-8;
            vx=-16;
            events.push_back({Cue::Boost,{x,z+12}});
        }
    for(auto t:map.tunnels)
        if(t.z==0)
        {
            double base=map.ground(std::clamp(x,t.left,t.right));
            slab(t.left,t.right,base+184,base+124,0,0);
        }
        else
        {
            double top=map.roof(t,std::clamp(x,t.left,t.right));
            // Leave room to approach the mouth and come to rest at its lip.
            if(!(old<=t.left && before>=t.z-12 && before<=t.z+13 && vz<=0))
                slab(t.left,t.right,top,t.z-(t.right-t.left)-32,0,0);
        }
    for(size_t i=0;i<map.boxes.size();++i)
    {
        auto b=map.boxes[i];
        if(opened[i] || std::abs(x-b.x)>24) continue;
        double rise=boxRise(i);
        b.z+=rise;
        // A monitor resting on a one-way shelf belongs to its upper lane.
        if(before<b.z-15 && vz>0)
        {
            bool overhead=false;
            for(auto d:map.decks)
                if(d.type==11 && b.x>=d.left && b.x<=d.right && std::abs(d.height(b.x,0,0)-b.z+15)<3)
                { overhead=true;break; }
            if(overhead) continue;
        }
        // A side hit requires the centre of the spinning player to reach the face.
        // Grazing the top corner on the way up still uses the normal slab response.
        bool sideStrike=(attack || rolling) && std::abs(x-b.x)<22 && std::abs(x-b.x)<std::abs(old-b.x)
            && std::abs(z+head*.5-b.z)<=15;
        if(!rise && (sideStrike || rolling || (attack && before>=b.z+15 && vz<=0)) && z<=b.z+15 && z+head>b.z-15)
        {
            opened[i]=1;
            int prize=i<map.prizes.size()?map.prizes[i]:6;
            if(prize==2 || prize==6) pickupTicks=54;
            if(prize==2) ++lives;
            if(prize==3) shoes=1200;
            if(prize==4 || prize>=7) {barrier=true; element=prize>=7?prize:0;}
            if(prize==5) invincible=1200;
            if(prize==6) rings+=10;
            if(!grounded && !sideStrike) { z=b.z+15;vz=4; }
            events.push_back({Cue::Ring,b});
            continue;
        }
        if(!rise && before+head<=b.z-15 && z+head>b.z-15 && vz>0) bump[i]=ticks;
        slab(b.x-15,b.x+15,b.z+15,b.z-15,0,0);
    }
    // Do not let air steering plant the feet halfway up a vertical
    // continuation. A short launch must land back on the curved surface.
    if(!walk)for(const auto& f:map.fillets){
        int dir=f.exitRight>1.43?1:f.exitLeft>1.43?-1:0;
        if(!dir)continue;
        double end=dir>0?f.right:f.left;
        if((old-end)*dir<=0 && (x-end)*dir>=0 &&
           map.ground(end+dir*1.01)>z+1 && map.ground(end-dir*.00001)<map.ground(end+dir*1.01)-10){
            x=end-dir*.01;vx=0;
        }
    }
    // A cliff must not snap the player to its top on a single step.
    if(walk && support<0 && std::abs(map.ground(old)-before)<1){
        for(const auto& f:map.fillets)
            if(std::min(old,x)<f.right && std::max(old,x)>f.left &&
               map.ground(x)<=map.ground(std::clamp(x,f.left,f.right))+2)return;
    }
    if((!map.jungle || map.workshop) && !map.carved(x) && !map.carved(old) && !map.climbing(old) && map.ground(x)>std::max(before,z)+std::max(.1,std::abs(x-old)*1.6) &&
       map.ground(old)<=before+1 && std::abs(x-old)>0)
    { x=old;vx=0; }
}
void hillStep(Input in)
{
    holdingDown=in.down;
    if(passageIndex>=0) {ridePassage();return;}
    patrol();
    if(map.jungle || map.workshop)
    {
        if((map.jungle && rideBend()) || swingStep(in)) return;
        if(grounded) airSkill=false;
        if(submerged() && element==7) {element=0;barrier=false;}
        if(!grounded && attack && in.pressed && !airSkill && vineIndex<0 && !stun)
        {
            airSkill=true;
            buffer=0;
            if(element==7) { vx=facing*12;vz=0; }
            else if(element==8) vz=6.5;
            else if(element==9) { vx=0;vz=-10; }
            else shield=std::max(shield,8);
        }

    }
    if(corkIndex>=0){
        const auto& rail=map.corks[corkIndex];
        rotation+=vx*3.4;
        x=std::clamp(x+vx,rail.x,rail.x+rail.width);
        z=rail.topAt(x);
        if(x==rail.x || x==rail.x+rail.width){corkIndex=-1;grounded=true;rolling=in.down;attack=false;}
        return;
    }
    if(vineDelay) --vineDelay;
    if(!grounded && !stun && !vineDelay && vineIndex<0 && vx>0)
        for(size_t i=0;i<map.vines.size();++i)
        {
            auto v=map.vines[i];
            if(x>=v.left && x<v.right-12 && std::abs(z+38-v.height(x,0,0))<15)
            { vineIndex=int(i);buffer=0;break; }
        }
    if(vineIndex>=0)
    {
        auto v=map.vines[vineIndex];
        vx=std::clamp(vx+.11,6.,13.);
        x=std::min(v.right,x+vx); z=v.height(x,0,0)-38;
        attack=rolling=false; vz=0;
        if(in.pressed || in.down || x>=v.right)
        {
            vineIndex=-1; vineDelay=20; buffer=0;
            attack=in.pressed; vz=attack?6.5:0;
        }
        return;
    }
    if(chuteIndex>=0)
    {
        auto tube=map.tunnels[chuteIndex];
        double length=(tube.right-tube.left)/256.;
        vx=std::min(16.,vx+.09);
        chuteU+=vx/480.;
        rotation+=vx*3.4;
        auto p=Course::chute(tube.left,tube.z,std::min(length,chuteU));
        x=p.x; z=p.z-17;
        if(chuteU>=length)
        {
            x=tube.right; z=tube.z-256*length; vx=std::min(vx,12.);
            chuteIndex=-1;
        }
        return;
    }
    if(loop>=0) { onLoop(in);return; }
    for(size_t i=0;i<map.decks.size();++i)
    {
        auto d=map.decks[i];
        if((d.type==5 || d.type==7 || d.type==FragileLip || d.type==RopeBridge) && age(i)>90 && (x<d.left-512 || x>d.right+512))
            trigger[i]=-1;
        if(d.type==1 || d.type==RopeBridge)
        {
            double u=std::clamp((x-d.left)/(d.right-d.left),0.,1.);
            sag[i]+=.21*((support==int(i) ? 16.*4*u*(1-u) : 0.)-sag[i]);
        }
    }
    if(support>=0 && grounded)
    {
        auto d=map.decks[support];
        if(fallTime(support,x)>=0 || (d.type==LogStream && d.phase(ticks,480)==0))
        {
            grounded=false;support=-1;tilt=0;
        }
        else
        {
            double from=x,feet=z;
            x+=d.shift(ticks)-d.shift(ticks-1);
            z=deckTop(support,x);
            if(d.type==MineCrate || d.type==Shuttle || d.type==6 || d.type==2 || d.type==3 || d.type==12)
            {
                solidContacts(from,feet,true);
                if(z<deckTop(support,x)-.1) {support=-1;grounded=false;}
            }
        }
    }
    if(returnRoll>0){
        if(!grounded || support>=0 || buffer || in.down || std::abs(vx)<.5)returnRoll=0;
        else {--returnRoll;in.direction=0;}
    }
    if(bankSlip>0)
    {
        --bankSlip;
        in.direction=0;
    }
    if(grounded && support<0 && map.climbing(x) && vx>=0 && std::abs(z-map.ground(x))<3)
    {
        if(vx<11) events.push_back({Cue::Boost,center()});
        rolling=true; vx=std::max(14.,vx); buffer=0;
    }
    double old=x,before=z;
    bool walk=grounded;
    // Gravity on a quarter pipe is integrated by height below. Applying
    // normal walking or rolling drag here would count the incline twice.
    const Course::Fillet* pipe=nullptr;
    if(walk && support<0 && std::abs(map.ground(old)-before)<1){
        for(const auto& f:map.fillets)
            if(old>=f.left && old<=f.right && (f.exitRight>1.43 || f.exitLeft>1.43)){
                pipe=&f;break;
            }
    }
    double limit=submerged()?3.:shoes?12.:6.;
    if(grounded)
    {
        chain=0;
        if(in.down && std::abs(vx)<.6 && (in.pressed || charge>0))
        {
            vx=0;
            charge=std::min(5.,charge*.995+(in.pressed ? 1.5 : 0.));
            rotation+=24*charge*facing;
            buffer=0;
            return;
        }
        if(charge>0) { vx=facing*(7+charge); charge=0; rolling=true; }
        if(in.down && std::abs(vx)>=1.03125) rolling=true;
        if(std::abs(vx)<.5 && !map.covered(x)) rolling=false;
        if(buffer)
        {
            // A jump from a steep uphill bank must not reverse the runner
            // when the stick is held uphill at walking speed.
            double forward=vx*std::cos(tilt);
            detach(6.5);
            if(map.jungle && in.direction*forward>=0 && in.direction*vx<0) vx=forward;
            walk=false;
        }
        else if(pipe && (std::abs(vx)>.01 || std::abs(tilt)>.12)){
            skid=false;
        }
        else
        {
            double slope=std::sin(tilt);
            // The inter-act ramps join different vertical map origins.
            if(map.climbing(x)) slope=0;
            // On steep block faces gravity must be able to overcome drive.
            // Keep normal walking assistance on gentle grades. Once grip is
            // lost, allow a downhill roll before accepting uphill drive again.
            const bool steepBlock=support>=0 && map.decks[support].block() && std::abs(slope)>.65;
            if(steepBlock && slope*vx>=0 && std::abs(vx)<1.25){
                bankSlip=24;
                in.direction=0;
                rolling=true;
            }
            if(!steepBlock && (map.jungle || map.workshop) && !rolling && slope*in.direction>0 && std::abs(vx)<3)
                slope=std::clamp(slope,-.25,.25);
            skid=(!rolling && vx*in.direction<-4);
            vx-=slope*(rolling && !returnRoll ? (vx*slope<0 ? .3125 : .078125) : .125);
            if(rolling || !in.direction)
            {
                double friction=rolling ? .0234375+(vx*in.direction<0?.125:0.) : .046875;
                vx-=std::clamp(vx,-friction,friction);
            }
            else if(vx*in.direction<limit) vx=in.direction*std::min(limit,vx*in.direction+(vx*in.direction<0?.5:shoes?.09375:.046875));
        }
    }
    if(!grounded)
    {
        if(grace && buffer) detach(6.5);
        if(launchTime>0 && in.direction>=0) --launchTime;
        else
        {
            launchTime=0;
            if(in.direction && vx*in.direction<limit) vx=in.direction*std::min(limit,vx*in.direction+(shoes?.1875:.09375));
        }
        if(!launchTime && !in.jump && attack && !rolling && vz>4) vz=4;
        if(!launchTime && vz>0 && vz<4 && std::abs(vx)>=.125) vx-=std::floor(vx*8)/256.;
        z+=vz;
        vz=submerged()?std::max(-5.,vz-.08):std::max(-16.,vz-.21875);
    }
    vx=std::clamp(vx,-17.,17.);
    x=std::clamp(x+vx*std::cos(tilt),arenaTime && (health || defeat<180) ? arenaEnd()-500 : -72.,arenaTime && (health || defeat<180) ? arenaEnd()-204 : map.finish+(map.jungle?148:0));
    // Spend speed along connected straight samples, not along X. On
    // tight arcs one tick can cross many samples of very different slope.
    int surface=-1;
    if(walk && support>=0 && map.decks[support].block()){
        int dir=vx<0?-1:1;
        double remaining=std::abs(vx);
        surface=support;x=old;
        while(remaining>0){
            const auto& part=map.decks[surface];
            double end=dir>0?part.right:part.left;
            double cosine=(part.right-part.left)/std::hypot(part.right-part.left,part.b-part.a);
            double distance=std::abs(end-x)/cosine;
            if(remaining<=distance){x+=dir*remaining*cosine;break;}
            x=end;remaining-=distance;
            int k=map.neighbor(surface,dir);
            if(k<0){
                x+=dir*remaining*cosine;surface=-1;break;
            }
            // A sharp convex break cannot supply the force needed to keep
            // the runner glued to the surface. Leave on the incoming tangent.
            const auto& following=map.decks[k];
            double incoming=std::atan2(dir*(part.b-part.a),part.right-part.left);
            double outgoing=std::atan2(dir*(following.b-following.a),following.right-following.left);
            bool cliff=outgoing< -1.32 && incoming>-.65;
            bool crest=incoming>.68 && incoming-outgoing>.62 && std::abs(vx)>=7;
            if(cliff || crest){
                z=dir>0?part.b:part.a;
                vz=std::abs(vx)*std::sin(incoming);vx*=std::cos(incoming);
                x+=dir*remaining*std::cos(incoming);
                z+=remaining*std::sin(incoming);
                grounded=false;support=-1;grace=cliff?6:0;tilt=0;
                attack=rolling;return;
            }
            surface=k;
        }
        x=std::clamp(x,-72.,double(map.finish));
    }
    if(map.jungle)
    {
        if(old>=13848 && old<=13992 && before<-484)
        {
            if(x<13848) {x=13848;vx=0;}
            if(x>=13992)
            {
                if(pitCleared && rolling && vx>5)
                {
                    vz=7.6;vx=3.4;grounded=walk=false;support=-1;
                    events.push_back({Cue::Boost,center()});
                }
                else {x=13991;vx=0;}
            }
        }
        if(walk && vx<-5 && old>=18112 && x<18112 && before<-400)
        {
            wallRun=1;grounded=false;attack=true;
            events.push_back({Cue::Boost,center()});
            return;
        }
        // The floor of the galleries is independent of the surface above.
        if(old>=5360 && old<5472 && before<-150) x=std::clamp(x,5361.,5471.);
        if(old>=7824 && old<8032 && before<-155) x=std::clamp(x,7825.,8031.);
        if(raidEnd<0 && old<=map.beacon+180 && x>map.beacon+180) {x=map.beacon+180;vx=0;}
        if(chase>0 && chase<1800 && x<map.bridgeX-300)
        {
            double front=map.runway()+chase*5.73;
            x=std::clamp(x,front-120,front+160);
        }
        }
    if(map.jungle || map.workshop)
    {
        if(enterPassage(old)) return;
        for(auto& path:map.passages)
            if(!path.spiral && old>=path.line.back().x && x<path.line.back().x)
            {x=path.line.back().x;vx=0;}
    }
    if(walk && support>=0 && map.decks[support].descent())
    {
        const auto& d=map.decks[support];
        // Limit travel along the face to one step of ground speed. Using
        // horizontal speed alone would skip most of the vertical section.
        double lo=0,hi=std::abs(vx),dir=vx<0?-1.:1.;
        for(int j=0;j<20;++j)
        {
            double mid=(lo+hi)*.5;
            double dz=d.height(old+dir*mid,0,0)-before;
            if(mid*mid+dz*dz>vx*vx) hi=mid; else lo=mid;
        }
        x=old+dir*hi;
    }
    else if(walk && support>=0 && map.decks[support].bank())
    {
        const auto& bank=map.decks[support];
        // PLAYER fallchk: lose grip below $280 on a steep face.
        if(!bankSlip && tilt>=tau/8 && vx>0 && vx<2.5)
        {
            detach(0);
            support=-1;
            rolling=attack;
            bankSlip=30;
            return;
        }
        // USA PLAYER balllmove and FCOL: on losing contact, retain the
        // incoming tangent velocity before the level shelf can take over.
        if(old<bank.right && x>=bank.right && vx>0)
        {
            double remaining=(x-bank.right)/(x-old);
            x=bank.right;
            z=bank.b;
            tilt=std::atan(bank.b-bank.height(bank.right-1,0,0));
            detach(0);
            support=-1;
            // A rolling exit is not a button jump (PLAYER jumpchk2).
            rolling=attack;
            vz=std::min(vz,15.75);
            x+=remaining*vx;
            z+=remaining*vz;
            return;
        }
    }
    rotation+=(attack && std::abs(vx)<4 ? facing*14 : vx*3.4);
    for(size_t i=0;i<map.tunnels.size();++i)
    {
        auto t=map.tunnels[i];
        if(t.z!=0 && old<=t.left && x>=t.left && vx>0 && std::abs(z-t.z)<16 && vz<=0)
        {
            chuteIndex=int(i); chuteU=0;
            rolling=grounded=true; attack=false;
            support=-1; vz=tilt=0;
            vx=std::max(8.,vx);
            x=t.left; z=t.z;
            return;
        }
    }
    // Sweep each entrance plane in its own tangent frame. A vertical
    // entrance is crossed by jumping or falling, even without X motion.
    if(!cooldown)for(size_t i=0;i<map.loops.size();++i){
        const auto& ring=map.loops[i];
        // Prefer an explicitly authored entrance before trying the return
        // trip from an exit. Preserve the same circle and leads in reverse.
        for(int j=0;j<2*ring.count;++j){
            auto route=ring.routes[j%ring.count];
            if(j>=ring.count){
                std::swap(route.start,route.finish);
                std::swap(route.approach,route.runout);
                route.direction=-route.direction;
            }
            auto mouth=ring.lead(route,false,route.approach);
            double dx=route.direction*std::cos(route.start),dz=route.direction*std::sin(route.start);
            double a=(old-mouth.x)*dx+(before-mouth.z)*dz;
            double b=(x-mouth.x)*dx+(z-mouth.z)*dz;
            if(a>route.approach+.001 || b<=0 || b<=a || (walk?vx*(dx*std::cos(tilt)+dz*std::sin(tilt)):vx*dx+vz*dz)<2 || std::abs((old-mouth.x)*dz-(before-mouth.z)*dx)>16 ||
               std::hypot(vx,vz)<4)continue;
            loop=int(i);activeLead=route;routeDistance=b;entry=route.direction;
            vx=entry*std::max(std::sqrt(ring.radius*1.27),std::hypot(vx,vz));
            grounded=true;support=-1;vz=0;launchTime=0;
            followLoop(ring);return;
        }
    }
    if(walk && pipe){
        // Integrate one tick along the sampled arc. Each straight sample
        // has constant tangential acceleration, including at a reversal.
        int uphill=pipe->exitRight>1.43?1:-1;
        double time=1,at=old;
        const double gravity=submerged()?.065:.12;
        for(size_t step=0;time>1e-8 && step<=map.profile.size()*2+2;++step){
            int dir=vx>0?1:vx<0?-1:-uphill;
            double end=dir>0?pipe->right:pipe->left;
            double foot=end-(dir==uphill?dir*.00001:0.);
            if((foot-at)*dir<=1e-8){
                if(dir==uphill){
                    x=end-dir*.01;z=map.ground(foot);vz=std::abs(vx);vx=0;
                    grounded=rolling=attack=false;tilt=0;support=-1;grace=launchTime=0;
                    return;
                }
                // Keep the downhill roll through a nearby spring runway.
                // Holding forward must not brake the return before the pad.
                // Jump or down cancels it, and slopes still cost energy.
                for(size_t i=0;i<map.pads.size();++i){
                    double gap=(at-map.pads[i])*uphill;
                    if(gap>0 && gap<240 && uphill*std::sin(map.padAngle(i))>.9999 &&
                       std::abs(map.springZ[i]-map.ground(at))<48 && std::abs(vx)>3){
                        rolling=true;returnRoll=70;break;
                    }
                }
                x=at+vx*time;break;
            }
            auto it=std::upper_bound(map.profile.begin(),map.profile.end(),at,
                [](double px,Point pt){return px<pt.x;});
            double next=foot;
            if(dir>0 && it!=map.profile.end())next=std::min(next,it->x);
            if(dir<0){
                while(it!=map.profile.begin() && (it-1)->x>=at)--it;
                if(it!=map.profile.begin())next=std::max(next,(it-1)->x);
            }
            double dz=map.ground(next)-map.ground(at);
            double distance=std::hypot(next-at,dz);
            double acceleration=-gravity*dz/distance;
            double speed=std::abs(vx);
            double dt=acceleration<0?std::min(time,speed/-acceleration):time;
            double travel=dt*(speed+.5*acceleration*dt);
            if(travel>=distance){
                double out=std::sqrt(std::max(0.,speed*speed+2*acceleration*distance));
                time-=2*distance/(speed+out);
                at=next;vx=dir*out;
            }else{
                at+=(next-at)*travel/distance;
                vx=dir*(speed+acceleration*dt);
                if(dt<time){vx=-uphill*1.e-7;rolling=true;bankSlip=16;}
                time-=dt;
            }
            x=at;
        }
    }
    if(walk && std::abs(vx)>=3){
        for(size_t i=0;i<map.corks.size();++i){
            const auto& rail=map.corks[i];
            double mouth=vx>0?rail.x:rail.x+rail.width;
            if((old-mouth)*vx<=0 && (x-mouth)*vx>0 && std::abs(before-rail.z)<12){
                corkIndex=int(i);support=-1;grounded=false;rolling=attack=true;
                vx=std::copysign(std::max(6.,std::abs(vx)),vx);
                tilt=vz=0;z=rail.topAt(x);return;
            }
        }
        if(support<0 && std::abs(map.ground(old)-before)<1)
            for(const auto& f:map.fillets){
                double end=vx>0?f.right:f.left,angle=vx>0?f.exitRight:f.exitLeft;
                if(angle>1.43 || angle<.83 || (old-end)*vx>=0 || (x-end)*vx<0)continue;
                x=end;z=map.ground(end);vz=std::min(12.,std::abs(vx)*std::sin(angle));
                vx*=std::max(.32,std::cos(angle));grounded=false;tilt=0;launchTime=12;
                rolling=attack=true;return;
            }
    }
    if(map.workshop && walk && vx>=3)
        for(auto ramp:map.kickers)
            if(old<ramp.x && x>=ramp.x && std::abs(before-ramp.z)<24)
            {
                z=ramp.z;vz=ramp.power;tilt=0;launchTime=20;
                grounded=false;rolling=attack=true;support=-1;
                events.push_back({Cue::Boost,center()});
                return;
            }
    // Side springs are 32 high, centered ten units above the editor
    // anchor. Only entering the outward face can fire the spring.
    double springFloor=-1e9;
    for(size_t i=0;i<map.pads.size();++i){
        if(std::cos(map.padAngle(i))<-.9999){
            const double face=map.springZ[i]-17,head=rolling || attack?28.:38.;
            if(!cooldown && vz>0 && before+head<=face && z+head>=face && std::abs(x-map.pads[i])<22){
                z=face-head;
                vz=-(i<map.springPower.size()?map.springPower[i]:10.);
                grounded=false;support=-1;springIndex=int(i);springTick=ticks;cooldown=18;
                events.push_back({Cue::Jump,center()});
            }
            continue;
        }
        double dir=std::sin(map.padAngle(i));
        if(std::abs(dir)<.9999)continue;
        double top=map.springZ[i]+26,base=top-32;
        double half=rolling || attack?7.:9.,head=rolling || attack?28.:38.;
        double from=(old-map.pads[i])*dir,to=(x-map.pads[i])*dir;
        double face=16+half,back=-2-half;
        if(to<back || to>face)continue;
        // Use the ordinary step allowance on the casing. An airborne
        // landing must cross the top before it can count as a tread.
        if(before>=top-(walk?10.:.01) && (walk || (vz<=0 && z<=top))){
            springFloor=std::max(springFloor,top);continue;
        }
        if(before+head<=base && z+head>base){
            z=base-head;vz=0;continue;
        }
        if(z>=top || z+head<=base)continue;
        if(from>=face-.001 && to<from){
            x=map.pads[i]+dir*face;
            if(!cooldown){
                grounded=attack=false;rolling=true;support=-1;tilt=vz=0;
                springIndex=int(i);springTick=ticks;cooldown=18;launchTime=14;returnRoll=0;
                vx=dir*(i<map.springPower.size()?map.springPower[i]:10);
                facing=dir>0?1:-1;events.push_back({Cue::Jump,center()});return;
            }
            vx=0;
        }else if(from<=back+.001 && to>from){x=map.pads[i]+dir*back;vx=0;}
    }
    solidContacts(old,before,walk);
    double floor=map.jungle?jungleFloor(x):map.ground(x);
    const auto* passage=map.corridor(x,before);
    if(!map.caves.empty())
    {
        auto* prior=map.corridor(old,before);
        if((prior && !passage && floor>before+18) ||
           (prior && passage && passage->height(x)>before+18 && prior->height(old)<=before+1) ||
           (passage && passage->headroom(x)<(rolling||attack?29.:39.) && passage->height(x)+passage->headroom(x)<map.ground(x)))
        {
            x=old;vx=0;passage=prior;floor=map.jungle?jungleFloor(x):map.ground(x);
        }
        if(passage)
        {
            floor=passage->height(x);
            double roof=floor+passage->headroom(x);
            if(roof<map.ground(x))
            {
                double head=rolling || attack ? 28. : 38.;
                if(z+head>roof) {z=roof-head;vz=std::min(vz,0.);}
            }
        }
    }
    int next=-1;
    for(size_t i=0;i<map.decks.size();++i)
    {
        auto d=map.decks[i];
        double at=x-d.shift(ticks);
        const double overhang=d.type==Weight?9.:4.;
        if(fallTime(i,x)>=0 || at<d.left-overhang || at>d.right+overhang) continue;
        double h=deckTop(i,x);
        if(d.type==LogStream && d.phase(ticks,480)==0)continue;
        double previous=d.height(old-d.shift(ticks-1),ticks-1,sag[i]);
        if(d.type>=MarblePillar)previous-=d.deltaZ;
        if(d.type==5) previous-=std::clamp(age(i)-1,0,8);
        if((d.block() || (d.type==0 && d.radius>0)) && (at<d.left || at>d.right)) continue;
        bool seam=d.terrain() && support>=0 && map.decks[support].terrain() && std::abs(previous-before)<10;
        bool carry=walk && (support==int(i) || (std::abs(h-before)<12 && (d.solid() || before>=previous-.1 || seam)));
        if(d.block()){
            carry=surface==int(i) || (walk && std::abs(h-before)<18 &&
                (d.solid() || before>=previous-.1 || (seam && support>=0 && map.decks[support].type==31)));
        }
        // A rising lift may overtake the player during the last upward
        // step. Require actual downward travel before taking a new rider.
        bool land=before>=previous-.1 && z<=h && z<=before && vz<=0;
        if(h>=floor && (carry || land))
        { floor=h; next=int(i); }
    }
    if(!rolling)
        for(size_t i=0;i<opened.size();++i)
        {
            auto b=map.boxes[i];
            b.z+=boxRise(i);
            if(!opened[i] && std::abs(x-b.x)<22 && before>=b.z+15 && b.z+15>=floor && z<=b.z+15)
            { floor=b.z+15;next=-1; }
        }
    for(auto t:map.tunnels)
        if(!t.z && x>=t.left && x<=t.right && before>=map.ground(old)+180 && z<=map.ground(x)+184)
        {
            double roof=map.ground(x)+184;
            if(roof>floor) { floor=roof; next=-1; }
        }
        else if(t.z && x>=t.left && x<t.right && before>=map.roof(t,old)-10 && z<=map.roof(t,x)+8)
        {
            double roof=map.roof(t,x);
            if(roof>floor) { floor=roof; next=-1; }
        }
    // Lava still hurts on contact, including when a previous hit wears off.
    for(const auto& pool:map.forge)
        if(pool.kind==ForgeKind::Lava && x>=pool.x-6 && x<=pool.x+pool.w+6 &&
           pool.y>floor && before>=pool.y-1 && z<=pool.y && vz<=0)
        {floor=pool.y;next=-1;}
    if(springFloor>floor){floor=springFloor;next=-1;}
    if((walk && floor>=before-19) || (z<=floor && vz<=0))
    {
        grounded=true;
        launchTime=0;
        support=next;
        z=floor;
        vz=0;
        attack=false;
        tilt=next<0 && std::abs(z-map.ground(x))<.1 ? std::clamp(map.angle(x),-.86,.86) : 0.;
        if(next<0 && passage)tilt=std::atan((passage->height(x+1)-passage->height(x-1))*.5);
        if(next>=0)
        {
            auto d=map.decks[next];
            if((d.type==5 || d.type==7 || d.type==RopeBridge || d.type==FragileLip) && age(next)<0){
                trigger[next]=ticks;
                if(d.fracture)for(size_t j=0;j<map.decks.size();++j)
                    if(map.decks[j].fracture==d.fracture)trigger[j]=ticks;
            }
            if(d.type==1) tilt=std::atan((deckTop(next,x+4)-deckTop(next,x-4))/8.);
            if(d.terrain()) tilt=d.bend?std::atan((d.height(x+1,0,0)-d.height(x-1,0,0))*.5):std::atan2(d.b-d.a,d.right-d.left);
            if(d.bank()) tilt=std::atan((d.height(x+1,0,0)-d.height(x-1,0,0))*.5);
        }
        if(map.jungle && walk && old<19968 && x>=19968 && vx>=4 && std::abs(z+16)<3)
        {
            vx=8.3;vz=8.87;tilt=0;launchTime=69;
            grounded=false;rolling=attack=true;support=-1;
            events.push_back({Cue::Boost,center()});
            return;
        }
        for(auto lip:map.launches)
            if(walk && old<lip.x && x>=lip.x && vx>=4 && std::abs(z-lip.z)<2)
            {
                // Reach the centre of the ring fan in 71 fixed steps.
                vx=4.2; vz=15.55; tilt=0; launchTime=77;
                grounded=false; rolling=attack=true; support=-1;
                events.push_back({Cue::Boost,center()});
                return;
            }
        if(!walk && element==9 && airSkill)
        {
            vz=7.5;grounded=false;attack=true;support=-1;airSkill=false;
            return;
        }
        // A horizontal spring can be a few pixels above its runway.
        // Preserve the launch roll on touchdown even with reverse input.
        if(!walk){
            bool sideLaunch=rolling && springIndex>=0 && ticks>=springTick && ticks-springTick<=18 &&
                std::abs(std::sin(map.padAngle(springIndex)))>.9999;
            rolling=(in.down || sideLaunch) && std::abs(vx)>.6;
        }
        for(size_t i=0;i<map.loops.size();++i)
        {
            auto l=map.loops[i];
            if(l.count || cooldown || std::abs(z-l.elevation)>15 || (old-l.x)*(x-l.x)>0 || old==x) continue;
            if(std::abs(vx)<4) continue;
            entry=vx>0 ? 1 : -1;
            vx=entry*std::max(map.workshop?std::max(11.,std::sqrt(l.radius*1.27)):11.,std::abs(vx));
            loop=int(i);
            phase=tilt=(entry>0 ? 0 : tau)+(x-l.x)/l.radius;
            support=-1;
            break;
        }
    }
    else
    {
        if(walk) {
            grace=6;attack=rolling;
            if(map.workshop && !map.jungle && (support<0 || map.decks[support].block())){
                vz=vx*std::sin(tilt);vx*=std::cos(tilt);
            }
        }
        grounded=false;
        support=-1;
        tilt=0;
    }
    for(size_t i=0;i<map.pads.size();++i)
        if(!cooldown && std::cos(map.padAngle(i))>-.9999 && std::abs(std::sin(map.padAngle(i)))<.9999 && std::abs(map.pads[i]-x)<(map.padAngle(i)?22:16) &&
           std::abs(z-map.springZ[i])<24 && (vz<=0 || map.padAngle(i)!=0))
        {
            grounded=rolling=attack=false;
            support=-1;
            springIndex=int(i); springTick=ticks;
            vz=i<map.springPower.size()?map.springPower[i]:10.;
            if(double dir=map.padAngle(i))
            {
                vx=vz*std::sin(dir);vz=std::max(0.,vz*std::cos(dir));
                facing=vx>0?1:-1;launchTime=14;
                if(vz<.01){vz=0;rolling=true;}
            }
            cooldown=18;
            tilt=0;
            events.push_back({Cue::Jump,center()});
        }
}
int guardianHits=0,guardianDelay=0,guardianTime=0,guardianFall=0;
bool poleReady() const {return map.goalMode==2 || (map.goalMode==3 && guardianFall>=45);}
Point guardian() const {
    if(map.fireBoss)
        return {map.goal.x+118*std::sin(guardianTime*.035),
                map.goal.z+92+36*std::cos(guardianTime*.07)+guardianFall*2};
    return {map.goal.x+96*std::sin(guardianTime*.027),
            map.goal.z+84+28*std::cos(guardianTime*.042)+guardianFall*2};
}
void updateGuardian()
{
    if(guardianFall){++guardianFall;return;}
    if(std::abs(x-map.goal.x)>440 || std::abs(z-map.goal.z)>300)return;
    ++guardianTime;
    if(guardianDelay)--guardianDelay;
    auto body=guardian();
    if(map.fireBoss && guardianTime%144==44)
    {
        for(int i=-1;i<=1;++i)
            shots.push_back({{body.x,body.z-24},i*1.9,-3.3,104,0,-4});
    }
    else if(!map.fireBoss && guardianTime%120==80)
    {
        double angle=std::atan2(z+18-body.z,x-body.x);
        shots.push_back({body,4*std::cos(angle),4*std::sin(angle),125,0,-2});
    }
    if(!guardianDelay && touches(body,29,25))
    {
        if(attack || rolling || invincible)
        {
            events.push_back({Cue::Crash,body});
            guardianDelay=42;shield=std::max(shield,44);grounded=false;
            support=-1;vx*=-.5;vz=4;attack=true;
            if(++guardianHits>=map.goalHits){guardianFall=1;score+=1000;shots.clear();}
        }
        else if(!shield)damage();
    }
}
void encounters(Point p)
{
    if(passageIndex>=0) return;
    if(map.jungle || map.workshop)
    {
        islandEvents();
        if(x>=map.second) miniCleared=true;
    }
    if(x>=map.second && respawn<map.second)
    {
        respawn=map.second;
        respawnZ=map.ground(respawn);
        events.push_back({Cue::Save,p});
    }
    for(auto post:map.posts)
        if(post.x>respawn && (map.jungle ? x>=post.x : std::abs(post.x-x)<15 && std::abs(post.z+18-p.z)<42))
        {
            respawn=post.x;
            respawnZ=map.jungle?std::max(post.z,map.lane(post.x,post.z)):post.z;
            events.push_back({Cue::Save,p});
        }
    if(chuteIndex<0 && !shield)
    {
        double head=z+(rolling || attack ? 31 : 40);
        if(forgeHit(head)){damage();return;}
        for(const auto& trap:map.traps)
            if(trap.touches(x,z,head,ticks)){damage();return;}
        for(auto s:map.spikes)
            if(std::abs(s.x-x)<s.width/2 && head>s.z-s.height/2 && z<s.z+s.height/2) {damage();return;}
        for(auto s:map.ceilingSpikes)
            if(std::abs(s.x-x)<s.width/2 && head>s.z-s.height && z<s.z) {damage();return;}
        for(auto s:map.teeth)
            if(std::abs(s.x-x)<12 && head>s.z && z<s.z+32) {damage();return;}
        for(auto s:map.wallTeeth)
            if(x>s.x-40 && x<s.x && z<s.z+6 && head>s.z-6) {damage();return;}
        if(support>=0 && map.decks[support].type==8 && map.decks[support].spikePhase(ticks)<2)
        { damage();return; }
    }
    for(auto& q:shots)
    {
        if(q.delay)
        {
            if(q.owner>=0 && dead[q.owner]) q.life=0;
            --q.delay;
            continue;
        }
        q.p.x+=q.dx; q.p.z+=q.dz;
        if(q.owner!=-2 && std::abs(q.dx)<2) q.dz-=.21875;
        --q.life;
        if(q.p.z<=map.lane(q.p.x,q.p.z))
        {
            q.life=0;
            if(q.owner==-3)
            {
                blastTick=ticks;blastX=q.p.x;
                events.push_back({Cue::Crash,q.p});
                if(!shield && x<=blastX+32 && z<map.ground(x)+60) {damage();return;}
            }
            continue;
        }
        for(size_t i=0;i<map.decks.size();++i)
        {
            auto d=map.decks[i];
            if(q.p.x<d.left || q.p.x>d.right || (!d.terrain() && !d.solid()) || fallTime(i,q.p.x)>=0) continue;
            double top=deckTop(i,q.p.x);
            if(q.p.z<=top && q.p.z>=d.underside(top)) {q.life=0;break;}
        }
        if(!q.life) continue;
        if(chuteIndex<0 && !shield && (element!=7 || q.owner==-5) && (q.owner==-2?touches(q.p,14,14):touches(q.p,6,6))) {damage();return;}
    }
    std::erase_if(shots,[](const Shot& q){return q.life<=0;});

    if(map.goalMode==3)updateGuardian();
    if((map.goalMode && !mini()) || (map.workshop && !map.jungle) || chuteIndex>=0 || (!arenaTime && x<arenaEnd()-352-(map.jungle && !mini()?94:0))) return;
    if(!arenaTime && mini()) health=6;
    if(!health)
    {
        ++defeat;
        if(mini() && defeat>90)
        {
            miniCleared=true;
            health=8;arenaTime=defeat=hitDelay=0;
            shots.clear();
            return;
        }
        if(defeat<=180 && defeat%8==0) events.push_back({Cue::Crash,craft()});
        return;
    }
    flyBoss();
    if(map.jungle) {islandAttack(); if(!arenaTime) return;}
    if(hitDelay) --hitDelay;
    auto b=craft();
    if(canHitShip() && !hitDelay && touches(b,24,24))
    {
        if(attack || rolling || invincible)
        {
            hitDelay=32;
            vx*=-.5; vz*=-.5;
            if(map.jungle) {vz=4;attack=true;shield=std::max(shield,46);}
            grounded=false;
            if(!--health) {score+=1000;defeat=1;}
            events.push_back({Cue::Crash,b});
        }
        else if(!shield) damage();
    }
    else if(!map.jungle && arenaTime>280 && !shield && touches(wreckingBall(),20,20)) damage();
}
