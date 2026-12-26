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
inline Mesh machine(Kind kind)
{
    Mesh m;
    bool fly=kind==Kind::Wasp,fish=kind==Kind::Fish,crab=kind==Kind::Crab;
    m.oval({},fly?Vec{21,10,10}:Vec{14,11,13},fly?gold:ruby,18,12);
    m.oval({-5,-8,3},{10,5,7},glass,16);
    m.oval({-9,-13,4},{3,1,3},mint);
    for(double side:{-1.,1.})
    {
        if(crab)
        {
            m.beam({side*9,0,0},{side*22,0,7},6,5,steel);
            m.oval({side*22,0,10},{7,7,8},ruby);
            m.oval({side*7,0,-12},{8,7,4},ivory);
        }
        else if(fly)
        {
            m.oval({side*7,0,12},{10,3,7},ivory);
            m.oval({side*7,0,0},{3,11,11},carbon);
        }
        else if(fish)
            m.tube({0,0,-9},{side*10,0,-22},5,1,steel);
        else
            m.oval({side*10,0,-9},{7,8,7},steel);
    }
    if(!crab && !fly && !fish) for(int j=1;j<=6;++j)
        m.oval({j*10.,0.,-7.+3*std::sin(j*1.6)},{7,7,7},j%2?ruby:gold);
    return m;
}
inline Mesh airship()
{
    Mesh m;
    m.oval({0,0,7},{39,27,26},steel,28,16);
    m.oval({0,0,18},{31,24,24},glass,28,16);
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
            return Vec{p.x,-81,p.z};
        };
        Vec prevLow,prevHigh;
        int n=int(tunnel.right-tunnel.left)/2;
        for(int i=0;i<=n;++i)
        {
            double u=i/128.;
            Vec p=path(u);
            Vec normal=front.cross(path(u+.001)-path(u-.001)).unit();
            Vec low=p-normal*25,high=p+normal*25,depth=front*76;
            if(i)
            {
                m.quad(prevLow,low,high,prevHigh,Paint{0x896650,.65});
                m.quad(prevLow,prevLow+depth,low+depth,low,steel);
                m.quad(prevHigh,high,high+depth,prevHigh+depth,steel);
                for(double side:{-1.,1.})
                {
                    Vec a=(side<0 ? prevLow : prevHigh)+depth;
                    Vec b=(side<0 ? low : high)+depth;
                    m.beam(a,b,5,7,i%8?bronze:gold);
                }
            }
            if(i%8==0) m.tube(low,high,2,2,bronze);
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
        m.quad(p+h+d,q+h+d,q+h+d+up*60,p+h+d+up*60,bark);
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
