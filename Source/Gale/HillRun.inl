// Additional fixed-step simulation for the continuous course.
bool skid=false;
struct Shot { Point p; double dx,dz; int life; };
std::vector<Shot> shots;
std::vector<unsigned char> opened;
std::vector<double> sag;
int chuteIndex=-1;
double chuteU=0;
int support=-1,health=8,hitDelay=0,arenaTime=0;
double respawn=0,respawnZ=0;
bool underground() const
{
    if(chuteIndex>=0) return true;
    for(auto t:map.tunnels)
        if(x>=t.left && x<=t.right && z<map.ground(x)+108) return true;
    return false;
}
Point craft() const
{
    return {map.finish-264+148*std::sin(arenaTime*.021),map.ground(map.finish)+119+15*std::cos(arenaTime*.043)};
}
Point wreckingBall() const
{
    auto p=craft();
    double a=1.14*std::sin(arenaTime*.045);
    return {p.x+95*std::sin(a),p.z-95*std::cos(a)};
}
double deckTop(size_t i,double at) const { return map.decks[i].height(at,ticks,sag[i]); }
struct Patrol
{
    double x,z;
    int direction=-1,rest=0,reload=0;
};
std::vector<Patrol> patrols;
void patrol()
{
    for(size_t i=0;i<patrols.size();++i)
    {
        if(dead[i] || std::abs(map.guards[i]-x)>640) continue;
        auto& e=patrols[i];
        Kind kind=map.foes[i].kind;
        if(kind==Kind::Fish)
        {
            // Come up through the bridge then drop below the waterline.
            double crest=map.foes[i].z+184;
            for(auto d:map.decks)
                if(d.type==1 && e.x>=d.left && e.x<=d.right) crest=d.a+58;
            double t=double((ticks+int(i)*47)%154)-55;
            e.z=std::max(map.foes[i].z-24,crest-.108*t*t);
            continue;
        }
        if(e.reload) --e.reload;
        if(e.rest)
        {
            --e.rest;
            if(e.rest==20 && kind==Kind::Wasp)
                shots.push_back({{e.x+16*e.direction,e.z-8},2.4*e.direction,-2.4,102});
            if(e.rest==22 && kind==Kind::Crab)
                for(double dir:{-1.,1.}) shots.push_back({{e.x+dir*19,e.z+9},dir*1.6,4.4,106});
            continue;
        }
        double dx=x-e.x;
        if(kind==Kind::Wasp)
        {
            if(!e.reload && dx*e.direction>36 && dx*e.direction<138 && z<e.z)
            { e.rest=45; e.reload=152; continue; }
            e.x+=e.direction*1.5;
            if(std::abs(e.x-map.guards[i])>=90) {e.direction=-e.direction;e.rest=12;}
            continue;
        }
        if(kind==Kind::Crab && !e.reload && std::abs(dx)<245)
        { e.rest=55; e.reload=173; continue; }
        double pos=e.x+e.direction*(kind==Kind::Crab?.5:1.);
        double h=map.ground(pos);
        for(auto d:map.decks)
            if(d.type<2 && pos>=d.left && pos<=d.right && std::abs(d.height(pos,ticks,0)+16-e.z)<24)
                h=d.height(pos,ticks,0);
        if(std::abs(h+16-e.z)>26 || std::abs(pos-map.guards[i])>68)
        { e.direction=-e.direction; e.rest=kind==Kind::Crab ? 16 : 8; }
        else { e.x=pos;e.z=h+16; }
    }
}
// Resolve the swept leading edge and head against the same slabs that
// HillScene draws. Internal seams in contiguous slopes are not walls.
void solidContacts(double old,double before,bool walk)
{
    double head=rolling || attack ? 31. : 42.;
    auto slab=[&](double left,double right,double top,double bottom,double dy,double dx)
    {
        constexpr double half=8;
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
    for(auto d:map.decks)
    {
        if(d.type==1 || x<d.left-64 || x>d.right+64) continue;
        double offset=d.shift(ticks);
        double at=std::clamp(x-offset,d.left,d.right);
        double h=d.height(at,ticks,0);
        slab(d.left+offset,d.right+offset,h,h-d.depth(),h-d.height(at,ticks-1,0),offset-d.shift(ticks-1));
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
    if(!attack && !rolling && !charge)
        for(size_t i=0;i<map.boxes.size();++i)
        {
            auto b=map.boxes[i];
            if(!opened[i]) slab(b.x-15,b.x+15,b.z+15,b.z-15,0,0);
        }
    // A cliff must not snap the player to its top on a single step.
    if(map.ground(x)>std::max(before,z)+std::max(.1,std::abs(x-old)*1.6) &&
       map.ground(old)<=before+1 && std::abs(x-old)>0)
    { x=old;vx=0; }
}
void hillStep(Input in)
{
    patrol();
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
        if(d.type==1)
        {
            double u=std::clamp((x-d.left)/(d.right-d.left),0.,1.);
            sag[i]+=.21*((support==int(i) ? 15.*std::sin(u*tau*.5) : 0.)-sag[i]);
        }
    }
    if(support>=0 && grounded)
    {
        auto d=map.decks[support];
        x+=d.shift(ticks)-d.shift(ticks-1);
        z=deckTop(support,x);
    }
    double old=x,before=z;
    bool walk=grounded;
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
        if(buffer) { detach(6.5); walk=false; }
        else
        {
            double slope=std::sin(tilt);
            // The inter-act ramps join different vertical map origins.
            if((x>=9668 && x<=map.beacon) || (x>=18318 && x<=map.second)) slope=0;
            skid=(!rolling && vx*in.direction<-4);
            vx-=slope*(rolling ? (vx*slope<0 ? .31 : .08) : .125);
            if(rolling || !in.direction)
            {
                double friction=rolling ? .0234375+(vx*in.direction<0?.125:0.) : .046875;
                vx-=std::clamp(vx,-friction,friction);
            }
            else if(vx*in.direction<6) vx+=in.direction*(vx*in.direction<0?.5:.046875);
        }
    }
    if(!grounded)
    {
        if(grace && buffer) detach(6.5);
        if(vx*in.direction<6) vx+=in.direction*.09375;
        if(!in.jump && attack && vz>4) vz=4;
        if(vz>0 && vz<4 && std::abs(vx)>=.125) vx*=.96875;
        z+=vz;
        vz=std::max(-16.,vz-.21875);
    }
    vx=std::clamp(vx,-17.,17.);
    x=std::clamp(x+vx*std::cos(tilt),arenaTime && health ? map.finish-538 : -72.,map.finish);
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
    solidContacts(old,before,walk);
    double floor=map.ground(x);
    int next=-1;
    for(size_t i=0;i<map.decks.size();++i)
    {
        auto d=map.decks[i];
        double at=x-d.shift(ticks);
        if(at<d.left-4 || at>d.right+4) continue;
        double h=deckTop(i,x);
        double previous=d.height(old-d.shift(ticks-1),ticks-1,sag[i]);
        if(h>=floor && (walk ? std::abs(h-before)<12 : before>=previous-.1 && z<=h && vz<=2))
        { floor=h; next=int(i); }
    }
    if(!attack && !rolling)
        for(size_t i=0;i<opened.size();++i)
        {
            auto b=map.boxes[i];
            if(!opened[i] && std::abs(x-b.x)<22 && before>=b.z+15 && b.z+15>=floor && z<=b.z+15)
            { floor=b.z+15;next=-1; }
        }
    for(auto t:map.tunnels)
        if(!t.z && x>=t.left && x<=t.right && before>=map.ground(old)+180 && z<=map.ground(x)+184)
            floor=std::max(floor,map.ground(x)+184);
        else if(t.z && x>=t.left && x<t.right && before>=map.roof(t,old)-10 && z<=map.roof(t,x)+8)
            floor=std::max(floor,map.roof(t,x));
    if((walk && floor>=before-19) || (z<=floor && vz<=0))
    {
        grounded=true;
        support=next;
        z=floor;
        vz=0;
        attack=false;
        tilt=next<0 && std::abs(z-map.ground(x))<.1 ? std::clamp(map.angle(x),-.86,.86) : 0.;
        if(next>=0)
        {
            auto d=map.decks[next];
            tilt=std::atan((deckTop(next,x+4)-deckTop(next,x-4))/8.);
            if(d.type==0) tilt=std::atan2(d.b-d.a,d.right-d.left);
        }
        if(!walk) rolling=in.down && std::abs(vx)>.6;
        for(size_t i=0;i<map.loops.size();++i)
        {
            auto l=map.loops[i];
            if(cooldown || std::abs(z-l.elevation)>15 || (old-l.x)*(x-l.x)>0 || old==x) continue;
            if(std::abs(vx)<4) continue;
            entry=vx>0 ? 1 : -1;
            vx=entry*std::max(11.,std::abs(vx));
            loop=int(i);
            phase=tilt=(entry>0 ? 0 : tau)+(x-l.x)/l.radius;
            support=-1;
            break;
        }
    }
    else
    {
        if(walk) {grace=6; attack=rolling;}
        grounded=false;
        support=-1;
        tilt=0;
    }
    for(size_t i=0;i<map.pads.size();++i)
        if(!cooldown && std::abs(map.pads[i]-x)<16 && std::abs(z-map.springZ[i])<24 && vz<=0)
        {
            grounded=rolling=attack=false;
            support=-1;
            vz=13.5;
            cooldown=18;
            tilt=0;
            events.push_back({Cue::Jump,center()});
        }
}
void encounters(Point p)
{
    if(x>=map.second && respawn<map.second)
    {
        respawn=map.second;
        respawnZ=map.ground(respawn);
        events.push_back({Cue::Save,p});
    }
    for(auto post:map.posts)
        if(post.x>respawn && std::abs(post.x-x)<15 && std::abs(post.z+18-p.z)<42)
        {
            respawn=post.x;
            respawnZ=post.z;
            events.push_back({Cue::Save,p});
        }
    if(chuteIndex>=0) return;
    for(auto s:map.spikes)
        if(!shield && std::abs(s.x-x)<23 && std::abs(s.z-z)<35) {damage();return;}
    for(size_t i=0;i<opened.size();++i)
    {
        auto b=map.boxes[i];
        if(!opened[i] && (attack || rolling) && std::hypot(b.x-p.x,b.z-p.z)<31)
        {
            opened[i]=1;
            rings+=10;
            if(!grounded) vz=4;
            events.push_back({Cue::Ring,b});
        }
    }
    for(auto& q:shots)
    {
        q.p.x+=q.dx; q.p.z+=q.dz;
        if(std::abs(q.dx)<2) q.dz-=.12;
        --q.life;
        if(q.p.z<=map.ground(q.p.x)) {q.life=0;continue;}
        if(!shield && std::hypot(q.p.x-p.x,q.p.z-p.z)<17) {damage();return;}
    }
    std::erase_if(shots,[](const Shot& q){return q.life<=0;});
    if(!health || x<map.finish-538) return;
    ++arenaTime;
    if(hitDelay) --hitDelay;
    auto b=craft(),w=wreckingBall();
    if(std::hypot(b.x-p.x,b.z-p.z)<49)
    {
        if((attack || rolling) && !hitDelay)
        {
            --health;
            hitDelay=45;
            score+=health?100:1000;
            events.push_back({Cue::Crash,b});
            vx=p.x<b.x ? -3. : 3.;
            vz=4;
            grounded=false;
        }
        else if(!shield && !hitDelay) damage();
    }
    else if(!shield && std::hypot(w.x-p.x,w.z-p.z)<32) damage();
}
