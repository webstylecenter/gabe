#pragma once
#include "Jungle.h"
namespace Gale
{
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
        m.trail.clear();m.switches.clear();m.swings.clear();m.loops.clear();m.prizes.clear();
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
        if(tag=="environment"){
            if(x!=1 && x!=2)return false;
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
        else if(tag=="ceilingSpike")m.ceilingSpikes.push_back(p);
        else if(tag=="spike") m.spikes.push_back({x,y+16});
        else if(tag=="spring") {m.pads.push_back(x);m.springZ.push_back(y);m.padAngles.push_back(b*tau/360.);m.springPower.push_back(int(std::clamp(a,4.,24.)));}
        else if(tag=="tv") {if(b && island)m.springMonitor=int(m.boxes.size());m.boxes.push_back(p);m.prizes.push_back(int(a));}
        else if(tag=="swing") m.swings.push_back(p);
        else if(tag=="mega") {if(m.largeRings.size()>=31)return false;m.largeRings.push_back(p);}
        else if(tag=="switch") m.switches.push_back(p);
        else if(tag=="bot")
        {
            if(a<0 || a>8 || b<0 || b>4 || w<0 || w>4096 || c<0 || c>16) return false;
            m.guards.push_back(x);m.foes.push_back({Kind(int(a)),y,d<0?-1:1,int(b),w,c});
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
                if(a<0 || a>2 || (b!=-1 && b!=1) || h<8 || h>2000 || m.decorations.size()>=2048)return false;
                m.decorations.push_back({x,y,w,h,int(a),int(b),c!=0});
            }
            else if(tag=="loop")
            {
                if(w<40 || w>256) return false;
                m.loops.push_back({x,w,y});
                if(!a)m.decks.push_back({x-128,x+128,y+2*w,y+2*w,11});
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
                if(k<0 || k>FragileLip || (k>1 && k!=3 && k!=8 && k!=9 && k!=11 && k<Lift)) return false;
                Deck part{x,x+w,y,y+h,k,b,240,c};
                if(part.pieces()<1 || (k==9 && w!=32) || (k==0 && (b<1 || b>2400)))return false;
                parts+=part.pieces();
                m.decks.push_back(part);
            }
            else return false;
        }
    }
    if(tag!="end" || m.profile.size()<2 || m.decks.size()>1500 || parts>3000 || m.guards.size()>512 ||
       m.loops.size()>160 || m.falls.size()>96 || m.passages.size()>96 || m.boxes.size()>1024) return false;
    auto order=[](Point a,Point b){return a.x<b.x;};
    std::stable_sort(m.profile.begin(),m.profile.end(),order);
    if(m.profile.front().x==m.profile.back().x)return false;
    std::sort(m.trail.begin(),m.trail.end(),order);
    result=std::move(m);
    return true;
}
}
