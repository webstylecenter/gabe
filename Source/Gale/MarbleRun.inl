// Device coordinates are immutable. Rebuild live surfaces on death or restart.
void syncForge(Forge& f)
{
    if(f.deck<0)return;
    auto& deck=map.decks[f.deck];
    deck.left=f.pos;deck.right=f.pos+f.w;
    deck.a=deck.b=f.top;
    deck.deltaZ=f.top-f.previous; // vertical delta for swept contacts
}
void resetForge()
{
    for(auto& f:map.forge){
        f.active=false;f.speed=0;f.pos=f.x;f.previous=f.top=f.y;
        syncForge(f);
    }
}
void moveWeight(Forge& f,int dir)
{
    double foot=f.top-f.w;
    double dx=0,half=rolling||attack?7.:9.;
    if(grounded && dir && z<f.top-1 && z+30>foot &&
       std::abs((dir>0?f.pos:f.pos+f.w)-x-dir*half)<1.6){
        dx=dir*.85;
        vx=dx;
    }
    double floor=-1e6;
    for(const auto& part:map.decks){
        if(!part.solid() || &part==&map.decks[f.deck])continue;
        double l=std::max(f.pos+dx,part.left),r=std::min(f.pos+dx+f.w,part.right);
        if(l>=r)continue;
        double top=std::max(part.height(l,ticks,0),part.height(r,ticks,0));
        if(top<=foot+.01)floor=std::max(floor,top);
        else if((part.block()?std::min(part.baseAt(l),part.baseAt(r)):part.underside(top))<f.top-.01)
            dx=0;
    }
    f.pos+=dx;
    if(!map.blocks)floor=std::max(floor,map.ground(f.pos+f.w*.5));
    f.speed=std::max(-12.,f.speed-.25);
    f.top=std::max(floor+f.w,f.top+f.speed);
    if(f.top==floor+f.w)f.speed=0;
}
void stepForge(Input in)
{
    using K=ForgeKind;
    for(auto& f:map.forge){
        f.previous=f.top;
        if(f.kind==K::Cube){moveWeight(f,in.direction);syncForge(f);}
    }
    for(auto& p:map.forge)if(p.kind==K::Plate){
        p.active=false;
        for(auto& f:map.forge)if(f.kind==K::Cube && std::abs(f.top-f.w-p.y)<1 &&
            f.pos+f.w*.5>=p.x && f.pos+f.w*.5<=p.x+p.w)p.active=true;
    }
    for(auto& f:map.forge){
        double u=std::fmod(ticks+f.offset,f.period)/f.period;
        if(f.kind==K::Surge){
            if(!f.active && x>=f.x+f.offset && x<f.x+f.w && z>=f.y-40 && z<f.y+f.h)f.active=true;
            if(f.active)f.pos=std::min(f.pos+f.setting,f.x+f.w);
        }else if(f.kind==K::Jet){
            f.active=u<.6;
            f.top=f.y+(f.active?4*f.h*(u/.6)*(1-u/.6):0.);
        }else if(f.kind==K::Column || f.kind==K::Gate)
            f.top=f.y+f.h*(.5-.5*std::cos(tau*u));
        else if(f.kind==K::Disc){
            if(f.setting){
                bool open=false;
                for(auto& p:map.forge)if(p.kind==K::Plate && p.setting==f.setting && p.active)open=true;
                double rate=f.h/(.7*f.period);
                f.top=std::clamp(f.top+(open?rate:-rate),f.y,f.y+f.h);
            }else{
                double drop=std::clamp((u-.8)/.085,0.,1.);
                f.top=f.y+f.h*(std::min(1.,u/.7)-drop*drop);
            }
            if(f.top<=f.y+.01 && f.previous>f.y+.01 && std::abs(x-f.x)<360)
                events.push_back({Cue::Crash,{f.pos,f.top}});
        }
        syncForge(f);
    }
}
bool forgeHit(double head) const
{
    using K=ForgeKind;
    for(auto& f:map.forge){
        if(f.kind==K::Surge && f.active && x>=f.x-8 && x<f.pos+7 && z<f.y+f.h && head>f.y)return true;
        if(x<f.x-6 || x>f.x+f.w+6)continue;
        if(f.kind==K::Lava && z<=f.y && head>f.y-f.h)return true;
        if(f.kind==K::Jet && f.active && head>f.top-10 && z<f.top+10)return true;
        if(f.kind==K::Disc && support!=f.deck && z<f.top-19 && head>f.top-50)return true;
        if(f.kind==K::Gate && head>f.top-f.h-48 && z<f.top && x>f.x && x<f.x+f.w)return true;
    }
    return false;
}
