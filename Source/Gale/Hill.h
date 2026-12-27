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
inline Mesh machinePart(Kind kind)
{
    Mesh m;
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
