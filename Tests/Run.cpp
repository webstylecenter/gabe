#include "../Source/Gale/Run.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <random>
using namespace Gale;

Course load(const char* path)
{
    std::ifstream stream(path);
    std::ostringstream data;
    data<<stream.rdbuf();
    Course c;
    auto error=Course::read(data.str(),c);
    if(!error.empty()) { std::cerr<<path<<" "<<error<<"\n"; std::exit(1); }
    return c;
}

Run setup(const Course& map,double x=0,double speed=0)
{
    Run r;
    r.start(map);
    r.x=x;
    r.z=map.ground(x);
    r.vx=speed;
    return r;
}

int main(int argc,char** argv)
{
    auto c=load("Content/Courses/Sunbreak.gale");
    auto reef=load("Content/Courses/Reef.gale");
    if(argc>1)
    {
        auto extra=setup(load(argv[1]));
        for(int i=0;i<6000 && !extra.won;++i) extra.step({1,true});
        assert(extra.won && extra.completed==1);
        std::cout<<"Editor course: "<<extra.ticks<<" steps, one full loop"<<std::endl;
    }
    auto a=setup(c);
    for(int i=0;i<128;++i) a.step({1});
    assert(a.rings==5 && a.vx==6);
    auto b=setup(c);
    b.step({0,false,true,true});
    auto shortJump=b;
    for(int i=0;i<25;++i)
    {
        b.step({0,false,true,false});
        shortJump.step({});
    }
    assert(b.z>130 && shortJump.z<90);
    auto d=setup(c);
    d.step({0,true,true,true});
    d.step({1});
    assert(d.rolling && d.vx>8);
    d.rings=30;
    d.damage();
    assert(!d.rings && d.drops[23].ttl && d.shield);
    auto e=setup(c);
    e.checkpoint=true;
    e.damage();
    assert(e.x==c.beacon && e.lives==2);
    auto landing=setup(c,1200);
    landing.z=118;
    landing.vz=-4;
    landing.grounded=false;
    landing.step({});
    landing.step({});
    assert(landing.grounded && landing.z==112);
    auto spring=setup(c,c.pads[0]);
    spring.step({});
    assert(spring.vz>10 && !spring.grounded);
    auto hit=setup(c);
    hit.x=hit.guard(0).x;
    hit.z=c.ground(hit.x);
    hit.vx=4;
    hit.step({1,true});
    assert(hit.dead[0] && hit.score==100);
    auto slow=setup(c,2899,9.3);
    for(int i=0;i<45 && slow.grounded;++i) slow.step({1});
    assert(!slow.grounded && !slow.completed && slow.loop<0);
    auto wall=setup(c,2899,16);
    for(int i=0;i<17;++i) wall.step({1});
    assert(wall.loop==0);
    wall.step({1,false,true,true});
    assert(wall.loop<0 && wall.vx<0 && wall.vz>10);
    auto roof=setup(c,2899,16);
    for(int i=0;i<60 && roof.phase<3.1;i++) roof.step({1});
    assert(roof.loop==0 && std::cos(roof.phase)<-.99);
    roof.step({1,false,true,true});
    assert(!roof.grounded && roof.loop<0 && roof.vz< -5 && roof.vx< -6);
    auto high=setup(c,930,6);
    for(int i=0;i<95;++i) high.step({1});
    std::cout<<"Upper route: "<<high.x<<" "<<high.z<<std::endl;
    assert(high.z>=110);
    for(auto course:{c,reef,load("Content/Courses/Amberwood.gale"),load("Content/Courses/Frostline.gale")})
    {
        for(auto l:course.loops)
        {
            auto rev=setup(course,l.x+2,-16);
            for(int i=0;i<120 && !rev.completed;++i) rev.step({-1});
            assert(rev.completed==1 && rev.x<=l.x && rev.vx<0);
        }
        auto f=setup(course);
        for(int i=0;i<6000 && !f.won;++i) f.step({1,true});
        std::cout<<course.name<<" "<<f.x<<" "<<f.ticks<<" "<<f.rings<<" "<<f.score<<" "<<f.completed<<std::endl;
        int result=f.score;
        f.step({});
        assert(result==f.score && f.won && f.checkpoint && f.completed==int(course.loops.size()));
    }
    std::mt19937 gen(9911);
    auto randomRun=setup(c);
    for(int i=0;i<80000;++i)
    {
        if(i%2000==0) randomRun=setup(c,gen()%11000,7);
        bool jump=gen()%46==0;
        randomRun.step({gen()%7==0 ? -1 : 1,gen()%4==1,jump,jump});
        assert(std::isfinite(randomRun.x+randomRun.z+randomRun.vx+randomRun.vz));
        assert(randomRun.x>=-100 && randomRun.x<=c.finish && randomRun.lives>0);
        assert(randomRun.loop<0 || (randomRun.grounded && size_t(randomRun.loop)<c.loops.size()));
    }
    assert(!Course::read("name bad\nground 0 0",c).empty() && c.finish==11840);
    assert(!Course::read("name test\nfinish nan",c).empty());
    std::cout<<"OK\n";
}
