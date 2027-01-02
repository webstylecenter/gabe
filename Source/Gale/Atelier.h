#pragma once
#include "Jungle.h"
namespace Gale
{
// Resolve old and new Studio exports after every collision strip is available.
// Height is a lane hint: a low tree below a ledge must stay in the tunnel.
inline void plantTrees(Course& m)
{
    for(auto& tree:m.decorations){
        if(tree.kind!=2)continue;
        const double hint=tree.z;
        double best=1e30;
        auto consider=[&](double z,double depth,bool oneWay){
            const double distance=std::abs(z-hint);
            if(distance>=best || z<-3000)return;
            tree.z=z;
            tree.oneWay=oneWay;
            tree.bury=std::min(std::clamp(tree.width*.075,4.,12.),depth*.55);
            best=distance;
        };
        if(!m.blocks)consider(m.ground(tree.x),64,false);
        for(const auto& cave:m.caves)if(cave.spans(tree.x))consider(cave.height(tree.x),48,false);
        for(const auto& d:m.decks){
            if(tree.x<d.left || tree.x>d.right || (!d.terrain() && d.type!=1))continue;
            double top=d.height(tree.x,0,0);
            double thickness=d.block()?top-d.baseAt(tree.x):d.type==1?12.:d.depth();
            if(thickness>.01)consider(top,thickness,d.type==31);
        }
        if(!tree.mounted)continue;
        auto seat=tree.monkey();
        for(size_t i=0;i<m.foes.size();++i){
            auto& foe=m.foes[i];
            if(foe.kind!=Kind::Monkey || foe.hanging)continue;
            auto near=[&](double x,double z){
                return std::abs(m.guards[i]-x)<.05 && std::abs(foe.z-z)<.05;
            };
            if(near(tree.x+std::min(tree.width*.28,42.),hint+tree.height*.63-19) ||
               near(seat.x,seat.z+hint-tree.z)){
                m.guards[i]=seat.x;
                foe.z=seat.z;
                foe.hanging=true;
            }
        }
    }
}

// Text records compiled by the browser. The original course never changes.
inline bool atelier(const std::string& data,Course& result)
{
    std::istringstream in(data);
    std::string tag;
    int island;
    double finish;
    if(!(in>>tag>>island>>finish) || tag!="Atelier1" || !(finish>=512 && finish<=48000)) return false;
    Course m;
    std::vector<Course::Passage> originals;
    if(island)
    {
        m=jungleCourse();originals.swap(m.passages);
        if(m.finish!=finish) return false;
        m.decks.clear();m.profile.clear();m.vines.clear();m.posts.clear();m.boxes.clear();
        m.trail.clear();m.switches.clear();m.swings.clear();m.fernModes.clear();m.loops.clear();m.prizes.clear();
        m.guards.clear();m.foes.clear();m.largeRings.clear();m.falls.clear();m.spikes.clear();
        m.pads.clear();m.springZ.clear();m.springPower.clear();m.springMonitor=-1;
    }
    else {m.finish=finish;m.beacon=finish+128;m.second=finish+256;}
    m.workshop=true;
    m.name=island?"Angel Island / Studio":"Gale Studio";
    int count=0,parts=0;
    while(in>>tag)
    {
        if(tag=="end") break;
        double x,y,w,h,a,b,c,d;
        if(++count>20000 || !(in>>x>>y>>w>>h>>a>>b>>c>>d)) return false;
        for(auto n:{x,y,w,h,a,b,c,d}) if(!std::isfinite(n) || std::abs(n)>60000) return false;
        if(std::abs(y)>2400 || std::abs(h)>3200) return false;
        Point p{x,y};
        if(tag=="blocks"){
            if(island || m.blocks)return false;
            m.blocks=true;
            // Keep the landscape sampler below the reachable play area.
            m.profile={{0,-8192},{finish,-8192}};
        }
        else if(tag=="death")m.deathY=y;
        else if(tag=="kill"){
            if(w<=0 || h<=0)return false;
            m.hazards.push_back({x,x+w,y-h,y});
        }
        else if(tag=="block"){
            if(w<=0 || a<0 || b<0 || c<30 || c>32 || m.decks.size()>=12000)return false;
            m.decks.push_back({x,x+w,y,y+h,int(c),a,b});
        }
        else if(tag=="lead"){
            if(m.loops.empty() || m.loops.back().count>=2 || (c!=1 && c!=-1) ||
               a<0 || b<0 || a>4096 || b>4096 || std::abs(w)>tau || std::abs(h)>tau)return false;
            auto& ring=m.loops.back();
            ring.routes[ring.count++]={w,h,a,b,int(c)};
        }
        else if(tag=="viewBounds"){
            if(w<=0)return false;
            m.viewLeft=x;m.viewRight=x+w;
        }
        else if(tag=="shard"){
            if(w<=0 || w>16.001 || a<0 || b<0 || c<1 || d<0 || ++parts>3000)return false;
            Deck shard{x,x+w,y,y+h,FragileLip,a,b};
            shard.fracture=int(c);
            shard.fallDelay=int(d);
            m.decks.push_back(shard);
        }
        else if(tag=="teeth"){
            if(w<4 || w>4096 || h<4 || h>2400 || a<0 || a>3 || b<0 || b>3600 || c<0 || c>7200 ||
               int(a)!=a || int(b)!=b || int(c)!=c || m.traps.size()>=512)return false;
            m.traps.push_back({x,y,w,h,int(a),int(b),int(c)});
        }
        else if(tag=="camera"){
            if(x<0 || x>3 || int(x)!=x)return false;
            m.cameraMode=int(x);
        }
        else if(tag=="fillet"){
            if(w<=0 || a<0 || b<0 || a>1.58 || b>1.58)return false;
            m.fillets.push_back({x,x+w,a,b});
        }
        else if(tag=="cork"){
            if(w<128 || w>2048 || h<32 || h>320 || m.corks.size()>=96)return false;
            m.corks.push_back({x,y,w,h});
        }
        else if(tag=="forge"){
            if(a<0 || a>7 || int(a)!=a || w<8 || w>4096 || h<0 || c<30 || c>3600 || d<0 ||
               m.forge.size()>=256 || (a==2 && (b<1 || b>24 || d>=w)) ||
               ((a==3 || a==5) && (b<0 || b>255 || int(b)!=b)))return false;
            m.forge.push_back({ForgeKind(int(a)),x,y,w,h,b,c,d});
        }
        else if(tag=="environment"){
            if(x!=1 && x!=2 && x!=3 && x!=4 && x!=5)return false;
            m.environment=int(x);
        }
        else if(tag=="free")m.goalMode=1;
        else if(tag=="pole" || tag=="boss")
        {
            if(m.goalMode || x<0 || x>finish)return false;
            m.goalMode=tag=="boss"?3:2;
            m.fireBoss=tag=="boss" && b==1;
            m.goal=p;m.goalHits=std::clamp(int(a),1,24);
        }
        else if(tag=="cut")
        {
            if(w<=0 || a<0 || b<0 || m.caves.size()>=2304)return false;
            m.caves.push_back({x,w,y,h,a,0,b-a});
        }
        else if(tag=="path")
        {
            if(!island || a<0 || a>=originals.size() || m.passages.size()>=96) return false;
            auto path=originals[size_t(a)];
            auto first=path.line.front();
            for(auto& q:path.line){q.x+=x-first.x;q.z+=y-first.z;}
            m.passages.push_back(std::move(path));
        }
        else if(tag=="ground") m.profile.push_back(p);
        else if(tag=="start") {m.testStart=true;m.spawn=p;}
        else if(tag=="ring") m.trail.push_back(p);
        else if(tag=="post") m.posts.push_back(p);
        else if(tag=="pool"){
            if(w<=0 || h>=0 || m.pools.size()>=128)return false;
            m.pools.push_back({x,x+w,y,y+h});
        }
        else if(tag=="ceilingSpike" || tag=="spike"){
            if((w && (w<4 || w>4096)) || (h && (h<4 || h>2400)))return false;
            if(!w)w=46;
            if(!h)h=32;
            if(tag=="spike")m.spikes.emplace_back(x,y+h/2,w,h);
            else m.ceilingSpikes.emplace_back(x,y,w,h);
        }
        else if(tag=="spring") {m.pads.push_back(x);m.springZ.push_back(y);m.padAngles.push_back(b*tau/360.);m.springPower.push_back(int(std::clamp(a,4.,24.)));}
        else if(tag=="tv") {if(b && island)m.springMonitor=int(m.boxes.size());m.boxes.push_back(p);m.prizes.push_back(int(a));}
        else if(tag=="swing" || tag=="fern"){
            if(tag=="fern" && (a<0 || a>15 || (b!=0 && b!=1)))return false;
            m.swings.push_back(p);
            m.fernModes.push_back(tag=="swing"?-1:b?16:int(a));
        }
        else if(tag=="crates"){
            if(a!=0 && a!=1)return false;
            parts+=3;
            for(int j=0;j<3;j++)
                m.decks.push_back({x-32,x+32,y+32,y+32,MineCrate,64,j*128.,a?-1.:1.});
        }
        else if(tag=="hatch" || tag=="drawbridge"){
            if(a<0 || a>15)return false;
            parts+=8;
            m.decks.push_back({x,x+128,y,y,tag=="hatch"?MineHatch:MineGate,16,a});
        }
        else if(tag=="mega") {if(m.largeRings.size()>=31)return false;m.largeRings.push_back(p);}
        else if(tag=="switch") m.switches.push_back(p);
        else if(tag=="bot")
        {
            if(a<0 || a>10 || b<0 || b>4 || w<0 || w>4096 || c<0 || c>16) return false;
            m.guards.push_back(x);m.foes.push_back({Kind(int(a)),y,d<0?-1:1,int(b),w,c,a==2 && h>0?h:264.84375});
        }
        else
        {
            if(w<1 || w>4096) return false;
            if(tag=="cave")
            {
                if(w<16 || a<52 || a>1200 || std::abs(b)>1600 || m.caves.size()>=2304)return false;
                m.caves.push_back({x,w,y,h,a,b});
            }
            else if(tag=="decor")
            {
                if(a<0 || a>4 || int(a)!=a || (b!=-1 && b!=1) || h<8 || h>2000 || m.decorations.size()>=2048)return false;
                if(a>=3 && (b!=-1 || c!=0))return false;
                if(a==4 && (w<24 || w>800 || h<32 || h>1800))return false;
                if(d<0 || d>3 || d!=int(d) || (d && a!=2 && a!=3))return false;
                m.decorations.push_back({x,y,w,h,int(a),int(b),c!=0,int(d)});
            }
            else if(tag=="loop")
            {
                if(w<40 || w>256) return false;
                m.loops.push_back({x,w,y});
                if(island && !a)m.decks.push_back({x-128,x+128,y+2*w,y+2*w,11});
            }
            else if(tag=="fall") {if(w>1024)return false;m.falls.push_back({x,y,w});}
            else if(tag=="vine") m.vines.push_back({x,x+w,y,y+h,11});
            else if(tag=="tube")
            {
                if(w<96 || std::abs(a)>180 || b<0 || b>8) return false;
                Course::Passage path;
                int steps=int(w/4);
                double len=0;
                for(int j=0;j<=steps;++j)
                {
                    double u=double(j)/steps;
                    Point next{x+w*u,y+h*u*u*(3-2*u)+a*std::sin(tau*u*b)};
                    if(j)len+=std::hypot(next.x-path.line.back().x,next.z-path.line.back().z);
                    path.line.push_back(next);path.distance.push_back(len);
                }
                m.passages.push_back(std::move(path));
            }
            else if(tag=="move")
            {
                if(b<30 || b>3600 || std::abs(a)>2400) return false;
                m.decks.push_back({x,x+w,y,y+h,Shuttle,a,b});
            }
            else if(tag=="ramp")
            {
                if(w<16 || h<0 || b<1 || b>512 || a<1 || a>20) return false;
                m.decks.push_back({x,x+w,y,y+h,0,b,240,c});
                m.kickers.push_back({x+w,y+h,a});
            }
            else if(tag=="deck")
            {
                int k=int(a);
                if(k<0 || k>FragileLip || (k>1 && k!=3 && k!=6 && k!=8 && k!=9 && k!=11 && k<Lift)) return false;
                if(k==6 && (w!=64 || b<16 || b>512 || c<0 || c>1.58))return false;
                Deck part{x,x+w,y,y+h,k,b,240,c};
                if(part.pieces()<1 || (k==9 && w!=32) || (k==0 && (b<1 || b>2400)))return false;
                parts+=part.pieces();
                m.decks.push_back(part);
            }
            else return false;
        }
    }
    if(tag!="end" || m.profile.size()<2 || m.decks.size()>12000 || parts>3000 || m.guards.size()>512 ||
       m.loops.size()>160 || m.falls.size()>96 || m.passages.size()>96 || m.boxes.size()>1024) return false;
    // A vertical edge has no width in the exported strip mesh. Join it
    // only where a steep uphill tangent meets a shelf of the same block.
    // Preserve the underside, including ceilings above other routes.
    std::vector<Deck> faces;
    std::vector<bool> folded(m.decks.size());
    for(int dir:{1,-1})for(int i=0;i<int(m.decks.size());++i){
        auto& ramp=m.decks[i];
        double width=ramp.right-ramp.left;
        if(!ramp.block() || (ramp.b-ramp.a)*dir<2*width)continue;
        double edge=dir>0?ramp.right:ramp.left;
        double foot=dir>0?ramp.b:ramp.a;
        for(int j=i+dir;j>=0 && j<int(m.decks.size());j+=dir){
            const auto& shelf=m.decks[j];
            if(shelf.type!=ramp.type)break;
            double nearX=dir>0?shelf.left:shelf.right;
            double top=dir>0?shelf.a:shelf.b;
            // A slightly overhanging node produces alternating floor and
            // cap strips. Only collapse a fold smaller than one editor unit.
            if(std::abs(nearX-edge)>.001){
                if(std::abs(nearX-edge)<1 && shelf.right-shelf.left<1 && top>foot)continue;
                break;
            }
            if(top<=foot+.001 || std::abs(ramp.baseAt(edge)-shelf.baseAt(edge))>.001)break;
            // Follow the shelf back to its thin tip. A real ceiling or
            // wider overhang must continue to block upward travel.
            std::vector<int> cap;
            double cursor=edge,ceiling=top;
            for(int k=j-dir;k>=0 && k<int(m.decks.size());k-=dir){
                const auto& d=m.decks[k];
                if(d.type!=ramp.type || std::abs((dir>0?d.right:d.left)-edge)>1)break;
                if(std::abs((dir>0?d.right:d.left)-cursor)>.001 ||
                   std::abs((dir>0?d.b:d.a)-ceiling)>.001)continue;
                cursor=dir>0?d.left:d.right;
                if(std::abs(cursor-edge)>1)break;
                ceiling=dir>0?d.a:d.b;
                cap.push_back(k);
                if(std::abs(ceiling-d.baseAt(cursor))<.001){
                    for(int n:cap)folded[n]=true;
                    break;
                }
            }
            // Reserve a fraction of a unit for vertical travel, so a long
            // final segment retains its original slope and running length.
            if(width>.25){
                double split=edge-dir*.125;
                double z=ramp.height(split,0,0),depth=z-ramp.baseAt(split);
                faces.push_back(ramp);
                auto& face=faces.back();
                if(dir>0){
                    ramp.right=face.left=split;ramp.b=face.a=z;ramp.cycleTicks=face.radius=depth;
                    face.b=top;face.cycleTicks+=top-foot;
                }else{
                    ramp.left=face.right=split;ramp.a=face.b=z;ramp.radius=face.cycleTicks=depth;
                    face.a=top;face.radius+=top-foot;
                }
            }else if(dir>0){ramp.b=top;ramp.cycleTicks+=top-foot;}
            else {ramp.a=top;ramp.radius+=top-foot;}
            break;
        }
    }
    for(int i=int(folded.size())-1;i>=0;--i)if(folded[i])m.decks.erase(m.decks.begin()+i);
    m.decks.insert(m.decks.end(),faces.begin(),faces.end());
    auto order=[](Point a,Point b){return a.x<b.x;};
    std::stable_sort(m.profile.begin(),m.profile.end(),order);
    if(m.profile.front().x==m.profile.back().x)return false;
    std::sort(m.trail.begin(),m.trail.end(),order);
    // Older exports omit the launch angle if the continuation is almost
    // vertical instead of exactly vertical. Recover it from both tangents.
    for(auto& f:m.fillets){
        for(int dir:{-1,1}){
            double end=dir>0?f.right:f.left;
            auto it=std::lower_bound(m.profile.begin(),m.profile.end(),end-.00001,
                [](Point p,double at){return p.x<at;});
            if(it==m.profile.begin() || it==m.profile.end() || it+1==m.profile.end() ||
               std::abs(it->x-end)>.00001)continue;
            auto slope=[&](int side){
                auto p=*(it+side);
                return std::atan2(dir*side*(p.z-it->z),std::abs(p.x-it->x));
            };
            if(slope(-dir)>1.32 && slope(dir)>1.32){
                // Include a sloping riser in the arc. A vertical wall is
                // a launch boundary and must remain solid above the lip.
                if(slope(dir)<1.55)
                    (dir>0?f.right:f.left)=(it+dir)->x;
                (dir>0?f.exitRight:f.exitLeft)=tau*.25;
            }
        }
    }
    // Append after strip merging, so each device keeps its deck index.
    for(auto& f:m.forge){
        if(f.kind<ForgeKind::Column)continue;
        f.deck=int(m.decks.size());
        double depth=f.kind==ForgeKind::Cube?f.w:f.kind==ForgeKind::Disc?22.:f.h+48.;
        m.decks.push_back({f.x,f.x+f.w,f.y,f.y,MarblePillar+int(f.kind)-4,depth});
    }
    plantTrees(m);
    result=std::move(m);
    return true;
}
}
