#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

namespace Gale
{
constexpr double tau=6.283185307179586;
struct Point { double x=0, z=0; };
struct Shelf { double left, right, z; };
struct Loop {
    double x,radius,elevation=0;
    struct Route {
        double start,finish,approach,runout;
        int direction;
        double sweep()const{
            double a=std::fmod((finish-start)*direction+tau*2,tau);
            return a<tau*.5?a+tau:a;
        }
    };
    int count=0;
    std::array<Route,2> routes{};
    Point lead(const Route& route,bool exit,double distance)const{
        double a=exit?route.finish:route.start;
        double along=(exit?1:-1)*distance*route.direction;
        return {x+radius*std::sin(a)+along*std::cos(a),
                elevation+radius*(1-std::cos(a))+along*std::sin(a)};
    }
};
enum class Kind { Crab, Wasp, Fish, Crawler, Ambush, Missile, Electric, Bloom, Monkey, Bat, Caterpillar };
struct Foe { Kind kind; double z; int direction=-1, motion=0; double range=0,speed=1,jumpHeight=264.84375;bool hanging=false; };
enum IslandDeck { Lift=16, LogStream, StepRock, DiveRock, RollFloor, RopeBridge,
    FloodGate, FlipStep, MistStone, Ceiling, DashGate, PitStone, FragileLip, Shuttle, MarblePillar=33, Press, Weight, Portcullis, MineCrate, MineHatch, MineGate };
struct Deck
{
    double left,right,a,b;
    int type; // 0 terrain, 1 bridge, 2 lift, 3 shuttle, 4 stone, 5 drop,
              // 6 pendulum, 7 collapsing lip, 8 spike drum, 9 wall, 10 rock, 11 pass-through turf
    double radius=0,cycleTicks=240,bend=0,deltaZ=0; // Pendulum length, or initial drum phase
    int fracture=0,fallDelay=0;
    int phase(int tick,int period) const {return ((tick-int(radius))%period+period)%period;}
    double flip(int tick) const {return std::clamp((30.-std::abs(phase(tick,120)-60))/10.,0.,1.);}
    bool present(int tick) const
    {
        if(type==FlipStep) return flip(tick)<.6;
        if(type==MistStone) return phase(tick,600)<300;
        return true;
    }
    int spikePhase(int tick) const { return (tick/8+int(radius))%8; }
    // A concave bank has a flat underside over the independent low route.
    bool descent() const { return type==15; }
    bool bank() const { return type==14 || descent(); }
    bool block() const {return type>=30 && type<=32;}
    double baseAt(double at) const {double u=std::clamp((at-left)/(right-left),0.,1.);return a-radius+(b-a+radius-cycleTicks)*u;}
    bool terrain() const { return block() || type==0 || type==11 || bank(); }
    // 12 is a piston extending underground, 13 is a fixed stone pier.
    bool pier() const { return type==12 || type==13; }
    bool solid() const { return type>=MarblePillar || type==30 || type==32 || type==Ceiling || type==FloodGate || type==DashGate || type==StepRock || type==DiveRock || type==PitStone || type==0 || bank() || (type>=8 && type<=10) || pier(); }
    int pieces() const { if(type==MineHatch || type==MineGate)return 8; if(fracture)return 1; return type==1 || type==7 || type==RopeBridge || type==FragileLip ? int((right-left)/16) : type==9 ? int((right-left)/4) : 1; }
    double oscillation(double tick) const
    {
        double f=std::fmod(tick,256.);
        double u=f<128 ? f : f-128;
        double v=u*(u+1)/64;
        if(u>64) v=128-(128-u)*(127-u)/64;
        return (radius<0 ? -1 : 1)*(f<128 ? v-64 : 64-v);
    }
    double angle(double tick) const { return (type==6 && bend>0?bend:tau*.25)*std::cos(tick*.032); }
    // MOVEDAI: start halfway along the upper edge. Three boxes, 128 ticks apart.
    Point crateOffset(double tick) const {
        double t=std::fmod(tick+cycleTicks+448.,384.);
        return {bend*(t<128?t-64:t<192?64:t<320?256-t:-64),
                t<128?0:t<192?128-t:t<320?-64:t-384};
    }
    double shift(double tick) const
    {
        if(type==MineCrate)return crateOffset(tick).x;
        if(type==Shuttle) return radius*(.5-.5*std::cos(tau*tick/cycleTicks));
        if(type==6) return radius*std::sin(angle(tick));
        return type==3 ? oscillation(tick) : 0.;
    }
    double depth() const {
        if(type>=MarblePillar)return radius;
        if(type==Ceiling || type==StepRock || type==DiveRock || type==FloodGate || type==DashGate || type==PitStone) return radius;
        return (type==0 || bank()) && radius>0 ? radius : pier() ? 224 : type==9 ? 64 : type==0 || type>=7 ? 32 : type==1 ? 16 : 21; }
    double underside(double top) const { return (bank()?a:top)-depth(); }
    double height(double x,double tick,double load) const
    {
        double u=std::clamp((x-left)/(right-left),0.,1.);
        if(descent())
        {
            // Bridge landing, rounded shoulder, steep face and quarter pipe.
            // Leave four horizontal units on the face so height stays single-valued.
            double fromEnd=std::clamp(right-x,0.,right-left);
            if(fromEnd<=80) return b+80-std::sqrt(6400-fromEnd*fromEnd);
            if(fromEnd<84) return b+80+(fromEnd-80)*(a-b-96)/4;
            double offset=std::max(0.,100-fromEnd);
            return a-16+std::sqrt(256-offset*offset);
        }
        if(bank())
        {
            // Ease out of the downslope, then curl up the far wall.
            double base=left+40;
            if(x<base) return a*std::pow((base-std::max(left,x))/40.,2);
            double t=std::clamp((x-base)/(right-base),0.,1.);
            return b*std::pow(t,5);
        }
        if(type==Shuttle) return a+(b-a)*(.5-.5*std::cos(tau*tick/cycleTicks));
        if(type==MineCrate)return a+crateOffset(tick).z;
        if(type==Lift) return a+(b-a)*(.5-.5*std::cos(tau*(tick+radius)/256.));
        if(type==LogStream) return a-(a-b)*phase(int(tick),480)/480.;
        if(type==RopeBridge) return a-(9+load)*4*u*(1-u);
        if(type==6) return a-radius*std::cos(angle(tick));
        if(type==2 || type==12) return a+oscillation(tick)*(type==12?.5:1);
        if(type==1) return a-load*4*u*(1-u);
        return a+(b-a)*u+4*bend*u*(1-u);
    }
};
struct Fall
{
    double x, top, width;
    double lip(bool hill) const { return hill ? 146 : 545-width*1.15; }
};

// Same file reader in the game and the headless tests. Only commit a valid course.
enum class ForgeKind { Lava, Jet, Surge, Plate, Column, Disc, Cube, Gate };
struct Forge {
    ForgeKind kind;
    double x,y,w,h,setting,period,offset;
    int deck=-1;
    double pos=0,top=0,speed=0,previous=0;
    bool active=false;
};
struct Course
{
    std::string name;
    double finish=0, beacon=0;
    double viewLeft=0,viewRight=0;
    double cameraX(double desired,double halfWidth) const {
        if(viewRight<=viewLeft)return desired;
        if(viewRight-viewLeft<=2*halfWidth)return (viewLeft+viewRight)*.5;
        return std::clamp(desired,viewLeft+halfWidth,viewRight-halfWidth);
    }
    struct RetractingSpikes {
        double x,z,width,length;
        int direction,interval,phase;
        double reach(int frame) const {
            if(!interval)return length;
            int t=(frame+phase)%(interval*2);
            return length*std::clamp(std::min(t,interval-t)/std::min(6.,interval*.5),0.,1.);
        }
        bool touches(double px,double foot,double head,int frame) const {
            double size=reach(frame);
            if(size<=0)return false;
            double sign=direction<2?1.:-1.;
            if(direction%2)return std::abs(px-x-sign*size*.5)<size*.5+7 && head>z-width*.5 && foot<z+width*.5;
            double mid=z+sign*size*.5;
            return std::abs(px-x)<width*.5 && head>mid-size*.5 && foot<mid+size*.5;
        }
    };
    std::vector<RetractingSpikes> traps;
    std::vector<Point> profile, trail;
    std::vector<Shelf> shelves;
    std::vector<Forge> forge;
    std::vector<Loop> loops;
    std::vector<Point> launches;
    struct Kicker { double x,z,power; };
    std::vector<Kicker> kickers;
    std::vector<Fall> falls;
    std::vector<double> pads, boosts, guards;

    double second=0;
    bool blocks=false;
    double deathY=-8192;
    struct KillBox {double left,right,bottom,top;};
    std::vector<KillBox> hazards;
    bool jungle=false,workshop=false,testStart=false;
    // Scenery is independent of the original island's scripted events.
    int environment=0,cameraMode=0;
    struct Fillet {double left,right,exitRight,exitLeft;};
    std::vector<Fillet> fillets;
    struct Cork {
        double x,z,width,height;
        double phaseAt(double at)const{return tau*std::clamp((at-x)/width,0.,1.);}
        double depthAt(double at)const{return .5*height*std::sin(phaseAt(at));}
        double topAt(double at)const{return z+.5*height*(1-std::cos(phaseAt(at)));}
    };
    std::vector<Cork> corks;
    bool mine() const {return environment==5;}
    bool marble() const {return environment==4;}
    bool meadow() const {return environment==3 || marble();}
    bool forest() const {return !mine() && !meadow() && (jungle || environment!=0);}
    bool scorched(double at) const {return environment==2 || (!environment && jungle && at>=beacon);}
    Point spawn;
    std::vector<Deck> vines;
    struct Passage
    {
        std::vector<Point> line; // feet sampled along the inside of the trunk
        std::vector<double> distance;
        bool spiral=false;
        Point sample(double s) const
        {
            if(s<=0) return line.front();
            if(s>=distance.back()) return line.back();
            size_t i=std::upper_bound(distance.begin(),distance.end(),s)-distance.begin();
            double t=(s-distance[i-1])/(distance[i]-distance[i-1]);
            auto a=line[i-1],b=line[i];
            return {a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t};
        }
    };
    std::vector<Passage> passages;
    double bridgeX=0;
    std::vector<int> fernModes; // -1 swing, 0..15 switch, 16 rising vine
    std::vector<Point> swings,largeRings,switches;
    int springMonitor=-1;
    static constexpr double drainLeft=16992,drainRight=17936;
    struct WaterZone {double left,right,surface,bottom;};
    std::vector<WaterZone> pools;
    struct SpikeBed {
        double x,z,width,height;
        SpikeBed(double X,double Z,double W=46,double H=32):x(X),z(Z),width(W),height(H){}
        SpikeBed(Point p):SpikeBed(p.x,p.z){}
    };
    std::vector<SpikeBed> ceilingSpikes;
    bool fireBoss=false;
    double waterLevel(double at,double drained) const
    {
        if(!jungle) return -9999;
        if(at>=4420 && at<4950) return -226;
        if(at>=8624 && at<9060) return -299;
        if(at>=13016 && at<20880)
            return at>=drainLeft && at<drainRight ? -440-290*drained : -440;
        return -9999;
    }
    double runway() const {return bridgeX-10640;}
    bool pit(double at) const {return jungle && ((at>=5360 && at<5472) || (at>=7920 && at<8032));}
    bool insidePassage(double at) const
    {
        for(auto& path:passages)
            if(at>path.line.front().x && at<path.line.back().x) return true;
        return false;
    }
    bool openSpan(double at) const
    {
        return (workshop && insidePassage(at)) || (jungle && (pit(at) || (at>=7824 && at<7920) || insidePassage(at) || std::abs(at-bridgeX)<80 || at>finish+128));
    }
    struct Cavern {
        double left,width,base,rise,clearance,bend;
        double taper=0;
        double headroom(double at) const {return clearance+taper*std::clamp((at-left)/width,0.,1.);}
        double height(double at) const {
            double u=std::clamp((at-left)/width,0.,1.);
            return base+rise*u+4*bend*u*(1-u);
        }
        bool spans(double at) const {return left<=at && at<=left+width;}
    };
    static constexpr double galleryDepth=440;
    struct Decoration {
        double x,z,width,height;
        int kind,layer;
        bool mounted=false;
        int model=0;
        bool oneWay=false;
        double bury=6;
        Point monkey() const {
            // Keep the grip below the lowest fronds on each imported crown.
            constexpr double grip[]={.63,.55,.49,.53};
            constexpr double reach[]={.28,.30,.32,.29};
            if(!model)return {x+std::min(width*.28,42.),z+height*.63-19};
            return {x+std::clamp(width*reach[model],24.,46.),z+std::max(41.,height*grip[model])-19};
        }
    };
    // 0 legacy course, 1 open build, 2 finish pole, 3 boss with a pole reward.
    int goalMode=0,goalHits=6;
    Point goal;
    std::vector<double> padAngles;
    double padAngle(size_t i) const {return i<padAngles.size()?padAngles[i]:0;}
    std::vector<Cavern> caves;
    std::vector<Decoration> decorations;
    bool vaultAt(double at,double z) const {
        if(marble())for(const auto& d:decorations)
            if(!d.kind && d.layer<0 && std::abs(d.x-at)<=d.width*.5 && z>=d.z && z<=d.z+d.height)return true;
        return false;
    }
    bool carved(double at) const {
        for(auto& cave:caves) if(cave.spans(at))return true;
        return false;
    }
    const Cavern* corridor(double at,double feet) const {
        const Cavern* best=nullptr;
        double top=ground(at);
        for(auto& cave:caves) if(cave.spans(at)) {
            double bottom=cave.height(at),roof=bottom+cave.headroom(at);
            if(bottom>top+.01 || (roof<top && feet>=roof) || feet<bottom-32)continue;
            if(!best || bottom>best->height(at))best=&cave;
        }
        return best;
    }
    double lane(double at,double feet) const {
        if(blocks){
            double best=-8192;
            for(const auto& d:decks)if(d.terrain() && at>=d.left && at<=d.right){
                double y=d.height(at,0,0);
                if(std::abs(y-feet)<std::abs(best-feet))best=y;
            }
            return best;
        }
        if(auto* cave=corridor(at,feet))return cave->height(at);
        return ground(at);
    }
    std::vector<Deck> decks;
    // The scan converter may interleave multiple floors in the same X span.
    // Match the endpoints in world space, preferring the shallow continuation.
    int neighbor(int index,int dir) const {
        const auto& d=decks[index];
        double end=dir>0?d.right:d.left, height=dir>0?d.b:d.a;
        auto matches=[&](const Deck& e){
            return e.block() && std::abs(end-(dir>0?e.left:e.right))<.001 &&
                std::abs(height-(dir>0?e.a:e.b))<.001 &&
                (dir>0?e.right>end:e.left<end);
        };
        int candidate=index+dir;
        if(candidate>=0 && candidate<int(decks.size()) && matches(decks[candidate])){
            const auto& e=decks[candidate];
            if(std::abs(e.b-e.a)<4*(e.right-e.left))return candidate;
        }
        int best=-1;
        double slope=1e12;
        for(int i=0;i<int(decks.size());++i){
            const auto& e=decks[i];
            if(!matches(e))continue;
            double grade=std::abs(e.b-e.a)/(e.right-e.left);
            if(grade<slope){slope=grade;best=i;}
        }
        return best;
    }
    std::vector<Shelf> tunnels;
    std::vector<Foe> foes;
    std::vector<SpikeBed> spikes;
    std::vector<Point> boxes,posts,treeSprings;
    std::vector<Point> teeth,wallTeeth,bumpers;
    std::vector<int> prizes,springPower;
    std::vector<double> springZ,palmBoxes;
    bool palmBox(double at) const { return std::find(palmBoxes.begin(),palmBoxes.end(),at)!=palmBoxes.end(); }
    // Back walls sit behind the playable lanes. The grass shelves
    // above them retain their directional contact tests.
    std::vector<Shelf> grottoes,climbs;
    bool climbing(double at) const
    {
        for(auto t:climbs) if(at>=t.left && at<t.right) return true;
        return false;
    }
    bool tubeFloor(double x) const
    {
        for(auto t:tunnels)
            if(t.z && x>=t.left && x<t.right && std::abs(ground(t.left)-t.z)<1) return true;
        return false;
    }
    bool byFalls(double x,double margin) const
    {
        if(hill()) for(auto f:falls)
            if(std::abs(f.x-x)<f.width*.5+margin) return true;
        return false;
    }
    bool covered(double x) const
    {
        for(auto t:tunnels) if(x>=t.left && x<=t.right) return true;
        return false;
    }
    // Centreline measured on the supplied 256 x 256 turn, with short
    // tangents at each end. Sample by distance, not by horizontal position.
    static Point chute(double start,double top,double u)
    {
        static constexpr Point line[]={{0,0},{46,0},{70,3},{89,10},{110,26},{122,45},
            {126,64},{126,81},{120,98},{111,112},{96,128},{86,144},{81,160},
            {81,176},{84,192},{91,208},{103,224},{125,243},{146,253},{165,256},{256,256}};
        static const auto distance=[]{
            std::array<double,std::size(line)> d{};
            for(size_t i=1;i<d.size();++i)
                d[i]=d[i-1]+std::hypot(line[i].x-line[i-1].x,line[i].z-line[i-1].z);
            return d;
        }();
        double part=std::floor(u),s=(u-part)*distance.back();
        size_t k=1;
        while(k+1<distance.size() && distance[k]<s) ++k;
        double t=(s-distance[k-1])/(distance[k]-distance[k-1]);
        auto a=line[k-1],b=line[k];
        return {start+256*part+a.x+t*(b.x-a.x),top+17-256*part-a.z-t*(b.z-a.z)};
    }
    // Roof of the continuous rock mass above a curved passage. Two
    // entrances may share X, but occupy independent height bands.
    double roof(Shelf passage,double at) const
    {
        double top=passage.z+256;
        for(auto d:decks)
            if(d.terrain() && at>=d.left && at<=d.right)
            {
                double h=d.height(at,0,0);
                if(h>=passage.z+128) top=std::min(top,h);
            }
        return top;
    }
    bool hill() const { return second>0; }
    double loopBase(Loop l) const { return hill() ? l.elevation : ground(l.x); }
    double ground(double x) const
    {
        auto b=std::upper_bound(profile.begin(),profile.end(),x,
            [](double at, Point p){ return at<p.x; });
        if(b==profile.begin()) return b->z;
        Point a=*(b-1);
        if(b==profile.end()) return a.z;
        double t=(x-a.x)/(b->x-a.x);
        if(hill()) return a.z+(b->z-a.z)*t;
        return a.z+(b->z-a.z)*t*t*(3-2*t);
    }

    double angle(double x) const
    {
        return std::atan((ground(x+1)-ground(x-1))*.5);
    }

    Point arc(Loop l,double a,double offset=0) const
    {
        return {l.x+(l.radius-offset)*std::sin(a),
                loopBase(l)+l.radius-(l.radius-offset)*std::cos(a)};
    }

    void makeTrail()
    {
        trail.clear();
        for(int i=0;110+460*i+160<finish;++i)
        {
            double start=110+460*i;
            bool skip=false;
            for(auto l:loops) if(std::abs(l.x-start-80)<l.radius+80) skip=true;
            if(skip) continue;
            for(int j=0;j<5;++j)
            {
                double x=start+40*j;
                trail.push_back({x,ground(x)+18+(i%3==1 ? 17.*j*(4-j) : 0.)});
            }
        }
        for(auto s:shelves)
            for(double x=s.left+30;x<s.right-12;x+=44) trail.push_back({x,s.z+18});
        for(auto l:loops)
            for(int i=1;i<20;++i) trail.push_back(arc(l,tau*i/20,17));
        std::sort(trail.begin(),trail.end(),[](Point a,Point b){return a.x<b.x;});
    }

    std::string validate() const
    {
        if(name.empty() || name.size()>32 || name.find_first_not_of(
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -")!=std::string::npos)
            return "Name: use 1-32 letters, digits, spaces or dashes";
        if(finish<1200 || finish>20000 || beacon<150 || beacon>finish-150)
            return "Invalid finish or checkpoint";
        if(profile.size()<2 || profile.size()>140 || profile.front().x> -200 ||
           profile.front().x< -600 || profile.back().x<finish+200 || profile.back().x>finish+600)
            return "Extend the ground 200-600 units before start and after finish";
        for(size_t i=0;i<profile.size();++i)
        {
            if(profile[i].z< -410 || profile[i].z>420 ||
               (i && profile[i].x-profile[i-1].x<60)) return "Ground height or spacing out of range";
        }
        if(loops.size()>12 || pads.size()>36 || boosts.size()>36 || guards.size()>72 ||
           shelves.size()>64 || falls.size()>20) return "Too many objects";
        for(auto const* items:{&pads,&guards,&boosts})
            for(double x:*items) if(x<60 || x>finish-60) return "Object outside course";
        for(auto s:shelves)
        {
            if(s.left<0 || s.right>finish || s.right-s.left<64 || s.right-s.left>1100 ||
               s.z>680) return "Invalid platform";
            for(double x=s.left;x<=s.right;x+=8)
                if(s.z<ground(x)+48) return "Platform too close to ground";
            if(s.z<ground(s.right)+48) return "Platform too close to ground";
        }
        for(size_t i=0;i<loops.size();++i)
        {
            auto l=loops[i];
            if(l.radius<90 || l.radius>180 || l.x<l.radius+100 || l.x>finish-l.radius-100)
                return "Invalid loop radius or position";
            for(double x=l.x-l.radius-12;x<=l.x+l.radius+12;x+=4)
                if(std::abs(ground(x)-ground(l.x))>.01) return "Loop needs flat ground";
            for(size_t j=0;j<i;++j)
                if(std::abs(l.x-loops[j].x)<l.radius+loops[j].radius+60) return "Loops overlap";
        }
        for(auto f:falls)
            if(f.x<0 || f.x>finish || f.top< -100 || f.top>780 || f.width<48 || f.width>(hill()?512:420))
                return "Invalid waterfall";
        return {};
    }

    static std::string read(const std::string& data,Course& out)
    {
        if(data.size()>65536) return "Course exceeds 64 KiB";
        Course c;
        std::istringstream input(data);
        std::string line;
        int lineNo=0;
        bool named=false,ended=false,marked=false;
        while(std::getline(input,line))
        {
            ++lineNo;
            if(!line.empty() && line.back()=='\r') line.pop_back();
            std::istringstream row(line);
            std::string key,extra;
            if(!(row>>key) || key.front()=='#') continue;
            std::string bad="Invalid line "+std::to_string(lineNo);
            if(key=="name" && !named)
            {
                named=true;
                std::getline(row>>std::ws,c.name);
                continue;
            }
            double a=0,b=0,d=0;
            if(!(row>>a)) return bad;
            if(key=="finish" && !ended) { c.finish=a; ended=true; }
            else if(key=="beacon" && !marked) { c.beacon=a; marked=true; }
            else if(key=="drone") c.guards.push_back(a);
            else if(key=="boost") c.boosts.push_back(a);
            else if(key=="spring") c.pads.push_back(a);
            else if(key=="ground" && row>>b) c.profile.push_back({a,b});
            else if(key=="loop" && row>>b) c.loops.push_back({a,b});
            else if(key=="shelf" && row>>b>>d) c.shelves.push_back({a,b,d});
            else if(key=="fall" && row>>b>>d) c.falls.push_back({a,b,d});
            else return bad;
            if(!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(d) || row>>extra) return bad;
        }
        if(auto error=c.validate();!error.empty()) return error;
        c.makeTrail();
        out=std::move(c);
        return {};
    }
};
}
