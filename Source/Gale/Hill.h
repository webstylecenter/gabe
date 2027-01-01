#pragma once
#include "Studio.h"

namespace Gale
{
inline Course hillside()
{
    Course c;
#if __has_include("HillData.inl")
    #include "HillData.inl"
#endif
    return c;
}
namespace Art
{
constexpr Paint cobalt{0x093ecb,.32},skyBlue{0x1678ef,.28},ruby{0xe82135,.24},glass{0x143550,.15,.45};

inline Mesh curled()
{
    Mesh m;
    m.oval({},{16,15,16},cobalt,32,20);
    for(int i=0;i<9;++i)
    {
        Vec n=spoke(i*tau/9),t=spoke(i*tau/9+1.57);
        m.tube(n*11,n*13+t*14,6,.2,i%3?cobalt:skyBlue,14);
        m.tube(n*9+front*9,n*9+t*12+front*9,4,.2,cobalt);
    }
    m.rim(front*11,8,2,skyBlue);
    m.oval(front*14,{6,2,6},cobalt);
    return m;
}
// Local origin is the hinge. Mirror the second assembly in the scene.
inline void crawlerShell(Mesh& m,double x,bool head)
{
    m.oval({x,0,0},{9,9,8},head?ruby:Paint{0x2877bb,.23,.49});
    m.tube({x,-6,-4},{x,-10,-4},5,5,carbon,18);
    m.rim({x,-10,-4},3,1,steel,14);
    m.oval({x,-11,-4},{1.6,1,1.6},gold);
    if(head){
        m.oval({x-4,-6,3},{5,4,5},ivory);
        m.oval({x-6,-9,3},{2,1.6,3},carbon);
        m.oval({x-8,0,-1},{4,7,3},gold);
    }else{
        m.tube({x,0,6},{x,0,9},6,5,gold);
        m.tube({x,0,9},{x,0,23},5,.15,ivory,12);
    }
}
inline Mesh machinePart(Kind kind)
{
    Mesh m;
    if(kind==Kind::Bat){
        constexpr Paint web{0x7949bd,.32,.28};
        m.tube({0,0,0},{11,0,9},2,1.6,carbon);
        m.tube({11,0,9},{22,0,-3},1.6,.6,carbon);
        for(int i=0;i<3;i++){
            double a=1+i*7;
            m.quad({a,0,-5},{a+3,0,-2},{a+7,0,-5},{11,0,9},web);
            m.quad({11,.1,9},{a+7,.1,-5},{a+3,.1,-2},{a,.1,-5},web);
            m.tube({11,0,9},{a,0,-5},1,.45,carbon);
        }
    }
    if(kind==Kind::Wasp)
    {
        m.oval({9,0,1},{11,2,5},Paint{0xb3edff,.22},16,8);
        m.tube({0,-2,0},{18,-2,3},1,.35,ivory);
        m.oval({0,0,0},{3,3,3},steel);
    }
    if(kind==Kind::Crab)
    {
        m.beam({},{13,0,3},5,5,steel);
        m.oval({12,0,4},{7,7,6},ruby);
        for(double dx:{-1.,1.})
            m.tube({12+dx*4,0,6},{12+dx*2,0,14},3.5,.5,ruby);
        m.oval({12,-6,4},{3,2,3},gold);
    }
    if(kind==Kind::Crawler)
    {
        m.tube({0,-9,0},{0,8,0},7,7,carbon,18);
        m.rim({0,-10,0},4,1.4,steel,14);
        m.box({0,-11,0},{8,1,1.5},gold);
    }
    return m;
}
inline Mesh machine(Kind kind)
{
    Mesh m;
    bool fly=kind==Kind::Wasp,fish=kind==Kind::Fish,crab=kind==Kind::Crab;
    if(kind==Kind::Ambush || kind==Kind::Missile)
    {
        Paint shell=kind==Kind::Ambush ? leaf : Paint{0x2744b4,.28,.45};
        if(kind==Kind::Missile)
        {
            m.oval({-7,0,1},{13,11,11},shell,16,10);
            m.oval({-7,-9,2},{7,3,6},ruby);
            m.oval({-10,-12,2},{3,1,3},carbon);
            m.oval({-11,-13,3},{1,1,1},ivory);
            for(int j=0;j<3;++j) m.oval({4.+6*j,0,0},{6,9.-j,8.-j},j==1 ? steel : shell);
            m.tube({17,0,0},{24,0,0},4,7,carbon,12);
            return m;
        }
        m.oval({},{19,10,9},shell);
        m.tube({10,0,0},{25,0,0},9,4,steel);
        m.rim({14,-8,2},7,2,shell,12);
        m.oval({-10,-7,7},{7,5,7},ivory);
        m.oval({-13,-11,7},{3,2,4},carbon);
        return m;
    }
    m.oval({},fly?Vec{21,10,10}:Vec{14,11,13},fly?gold:ruby,18,12);
    m.oval({-5,-8,3},{10,5,7},glass,16);
    m.oval({-9,-13,4},{3,1,3},mint);
    for(double side:{-1.,1.})
    {
        if(crab)
        {
            m.oval({side*9,0,1},{5,6,5},steel);
            m.oval({side*7,0,-12},{8,7,4},ivory);
        }
        else if(fly)
        {
            m.oval({side*7,0,0},{3,11,11},carbon);
        }
        else if(fish)
            m.tube({0,0,-9},{side*10,0,-22},5,1,steel);
    }
    if(kind==Kind::Crawler)
    {
        m.oval({7,0,0},{12,12,12},ruby);
        m.oval({10,-11,2},{4,2,4},carbon);
        m.tube({14,0,-4},{23,0,-3},4,3,steel);
    }
    return m;
}
// The same grip coordinates drive arms, collision and projectile origins.
inline void palmPerch(Mesh& mesh,const Course::Decoration& tree,Vec root)
{
    struct Style { Paint wood,band,green;double radius,sweep,offset; };
    static constexpr Style styles[]={
        {bark,{0xa97943},jade,5.,.11,0},
        {{0x98633e},{0xd8a672},{0x3e6832},4.2,.11,.008},
        {{0x826957},{0xae936f},{0x8c9427},3.6,.085,.013},
        {{0xbd692d},{0xf3a742},{0x7fbb26},5.,.13,0}
    };
    const auto& style=styles[tree.model];
    auto seat=tree.monkey();
    Vec grip{seat.x,0,seat.z+19};
    Vec stem{root.x+tree.width*style.offset,root.y,grip.z-std::min(28.,tree.height*style.sweep)};
    Vec start=grip-right*12;
    auto arc=[&](double t){
        return stem+(start-stem)*t+up*(t*(1-t)*(start.z-stem.z)*.74);
    };
    for(int j=0;j<7;++j){
        double t=j/7.,u=(j+1)/7.;
        double r=style.radius+(2.6-style.radius)*t;
        mesh.tube(arc(t),arc(u),r,style.radius+(2.6-style.radius)*u,style.wood,10);
        if(j && (tree.model!=3 || j%2))
            mesh.tube(arc(t),arc(t+.036),r+.35,r+.18,style.band,10);
    }
    Vec tip=grip+right*17;
    mesh.tube(start,tip,2.7,2.15,style.wood,10);
    // Folded leaflets continue beyond the grip, leaving the face exposed.
    int count=tree.model==2?7:4;
    for(int j=0;j<count;++j){
        double u=double(j)/(count-1);
        Vec end=tip+right*(8+10*u)+up*(12-21*u)+front*(j%2?3:-3);
        Vec mid=(tip+end)*.5+up*4;
        Vec span=(end-tip).cross(front).unit()*(tree.model==2?1.35:2.6);
        mesh.quad(tip,mid+span,end,mid+front*1.5,style.green.tint(1.13));
        mesh.quad(tip,mid+front*1.5,end,mid-span,style.green.tint(.78));
    }
}

// Armoured jungle robots use the same wheel, claw and wing hinges as the coast.
inline Mesh jungleRobot(Kind kind,bool hanging=false)
{
    Mesh m;
    if(kind==Kind::Caterpillar){crawlerShell(m,0,false);return m;}
    if(kind==Kind::Bat){
        m.oval({0,0,0},{10,8,10},Paint{0x38226b,.25,.38});
        for(double s:{-1.,1.}){
            m.tube({s*6,0,6},{s*9,0,16},4,.3,ruby);
            m.oval({s*4,-6,2},{4,3,4},ivory);
            m.oval({s*4-1,-9,2},{1.7,1,2.7},carbon);
            m.tube({s*4,-6,-4},{s*3,-7,-10},2,.2,ivory);
        }
        m.oval({0,-9,-2},{3,2,2},ruby);
        return m;
    }
    constexpr Paint violet{0x52339a,.3,.45}, blue{0x1678d9,.25,.5};
    if(kind==Kind::Bloom)
    {
        m.tube({0,0,-18},{0,0,9},6,4,jade);
        for(double s:{-1.,1.})
        {
            m.tube({0,0,-12},{19*s,0,-4},6,.4,leaf);
            m.oval({6*s,0,8},{8,10,9},ruby);
            m.tube({6*s,0,10},{12*s,0,20},5,.6,coral);
        }
        m.oval({0,-9,10},{8,3,5},carbon);
        m.oval({0,-12,10},{4,2,3},core);
        return m;
    }
    if(kind==Kind::Monkey)
    {
        Vec last{7,0,-6};
        for(int j=0;j<=16;++j)
        {
            Vec p{12+10*std::sin(j*.32),0,7-12*std::cos(j*.32)};
            m.tube(last,p,2.4,2.4,j%2?gold:bronze);
            last=p;
        }
        m.oval({0,0,-5},{10,9,12},bronze);
        m.oval({-3,0,9},{12,10,10},copper);
        m.oval({-6,-7,9},{9,5,7},ivory);
        for(double s:{-1.,1.})
        {
            m.oval({-8+s*4,-12,11},{2,1,3},black);
            if(hanging){
                Vec elbow{s*16,-2,7},grip{s*11,0,19};
                m.tube({s*7,0,-1},elbow,3.3,2.7,steel);
                m.oval(elbow,{3.4,3.4,3.4},bronze);
                m.tube(elbow,grip,2.7,2.2,alloy);
                m.oval(grip,{4.6,4.7,4.7},gold);
                m.oval({s*6,-4,-15},{4,5,3},steel);
            }else{
                m.tube({s*7,0,-1},{s*14,0,-14},4,3,steel);
                m.oval({s*14,0,-14},{5,5,4},gold);
            }
        }
        return m;
    }
    if(kind==Kind::Electric || kind==Kind::Wasp || kind==Kind::Fish)
    {
        if(kind==Kind::Electric)
            for(double s:{-1.,1.}) for(int j=0;j<3;++j)
            {
                Vec p{j*10.,-5,s*6};
                m.tube(p,p+Vec{8,0,8*s},1.6,1,mint);
                m.tube(p+Vec{8,0,8*s},p+Vec{10,0,0},1,1.6,mint);
            }
        m.oval({-8,0,0},{13,10,10},blue,18,12);
        for(int i=0;i<5;++i)
            m.oval({5.+6*i,0,3*std::sin(i*1.25)},{5,6.-i,6.-i},i%2?steel:blue,12,8);
        m.tube({-18,0,1},{-29,0,0},4,.5,ivory);
        m.oval({-12,-8,2},{6,3,6},ivory);
        m.oval({-14,-11,2},{2,1,3},carbon);
        m.tube({-8,0,-8},{-10,0,-13},4,3,ruby);
        return m;
    }
    if(kind==Kind::Crawler)
    {
        m.oval({2,0,0},{18,13,13},violet,20,12);
        for(int i=0;i<4;++i)
        {
            double a=i*.68;
            Vec p{2-13*std::cos(a),0,11*std::sin(a)};
            m.tube(p,p+Vec{8,0,5},5,.6,steel,9);
        }
        m.oval({-13,-5,1},{8,7,7},ruby);
        m.oval({-16,-11,2},{4,2,4},ivory);
        m.oval({-18,-13,2},{1.6,1,2},carbon);
        return m;
    }
    m=machine(kind);
    if(kind==Kind::Ambush)
    {
        m.rim({14,-10,2},5,1.3,gold,16);
        m.tube({-16,0,3},{-28,0,6},4,2,ruby);
    }
    return m;
}
inline Mesh fireBreather()
{
    Mesh m;
    constexpr Paint enamel{0x433589,.29,.45},heat{0xff6107,.4,0,5};
    m.oval({},{37,24,23},enamel,24,16);
    m.oval({0,0,14},{20,18,15},glass,20,12);
    m.oval({-8,-20,4},{17,6,6},carbon);
    for(double side:{-1.,1.})
    {
        m.oval({-8+side*7,-26,5},{4,2,2},heat);
        Vec p{side*31,0,0};
        m.tube(p-up*12,p+up*11,12,9,steel,14);
        m.tube(p-up*16,p-up*9,8,7,carbon,14);
        m.tube(p-up*14,p-up*30,6,.1,heat);
    }
    m.tube({-22,-10,-8},{-38,-10,-8},7,10,steel,16);
    m.tube({-38,-10,-8},{-41,-10,-8},9,9,heat,16);
    m.tube({0,0,-12},{0,0,-28},13,8,steel,16);
    m.tube({0,0,-25},{0,0,-32},7,4,heat);
    return m;
}
inline Mesh airship(Mesh m={})
{
    if(m.vertices.empty())
    {
        m.oval({0,0,7},{39,27,26},steel,28,16);
        m.oval({0,0,18},{31,24,24},glass,28,16);
    }
    else
    {
        m.oval({0,0,-3},{40,29,17},steel,32,14);
        m.oval({0,0,10},{38,28,5},carbon,32,10);
        m.oval({0,-21,10},{33,9,5},gold,32,10);
    }
    m.oval({0,-18,0},{42,14,12},ruby,26,10);
    for(double side:{-1.,1.})
    {
        m.box({37*side,0,0},{14,34,13},gold);
        m.oval({27*side,-22,2},{6,5,5},mint);
    }
    m.box({0,-30,3},{28,4,7},carbon);
    for(int j=-2;j<3;++j) m.box({5.*j,-33,3},{2,2,4},gold);
    return m;
}
inline Mesh passage(const Course& map,Shelf tunnel)
{
    Mesh m;
    if(tunnel.z!=0)
    {
        auto path=[&](double u)
        {
            auto p=Course::chute(tunnel.left,tunnel.z,u);
            return Vec{p.x,33,p.z};
        };
        Vec prevLow,prevHigh;
        int n=int(tunnel.right-tunnel.left)/2;
        for(int i=0;i<=n;++i)
        {
            double u=i/128.;
            Vec p=path(u);
            Vec normal=front.cross(path(u+.001)-path(u-.001)).unit();
            Vec low=p-normal*17,high=p+normal*23,depth=front*81;
            if(i)
            {
                Paint panel=i%16<8 ? Paint{0x886354,.78,0,.12} : Paint{0x755047,.78,0,.12};
                m.quad(prevLow,low,high,prevHigh,panel);
                Paint lining{0x708796,.47,.23,.08};
                m.quad(prevLow,prevLow+depth,low+depth,low,lining);
                m.quad(prevHigh,high,high+depth,prevHigh+depth,lining);
                for(double side:{-1.,1.})
                {
                    Vec a=(side<0 ? prevLow : prevHigh)+depth;
                    Vec b=(side<0 ? low : high)+depth;
                    m.beam(a,b,6,7,i%8?Paint{0x753820}:gold);
                }
            }
            if(i%8==0)
            {
                m.tube(low,high,1.3,1.3,bronze);
                for(double inset:{.17,.83})
                    m.oval(low+(high-low)*inset+front*1.5,{1.5,1,1.5},gold,8,5);
            }
            prevLow=low;prevHigh=high;
        }
        return m;
    }
    for(double x=tunnel.left;x<tunnel.right;x+=8)
    {
        double next=std::min(x+8,tunnel.right);
        Vec p{x,58,map.ground(x)-6},q{next,58,map.ground(next)-6};
        Vec h=up*130,d=front*112;
        m.quad(p,q,q+h,p+h,Paint{0x342c36});
        m.quad(p+h,q+h,q+h+d,p+h+d,steel);
        m.quad(p+h+d,q+h+d,q+h+d+up*55,p+h+d+up*55,bark);
        Vec top=p+h+up*60,end=q+h+up*60;
        m.quad(top,end,end+d,top+d,leaf);
        m.quad(top+d-up*5,end+d-up*5,end+d,top+d,Paint{0x50852c});
        if(int(x-tunnel.left)%64==0)
        {
            m.tube(p,p+h,7,7,steel);
            m.tube(p+h,p+h+d,8,8,bronze);
            for(double z:{26.,86.}) m.box(p+up*z+front*6,{17,8,9},bronze);
            m.box(p+h+d,{18,10,12},copper);
        }
    }
    return m;
}
}
}
