#include "../Source/Gale/Studio.h"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace Gale;
using namespace Gale::Art;
int main()
{
    std::ifstream stream("Content/Courses/Sunbreak.gale");
    std::ostringstream data;
    data<<stream.rdbuf();
    Course c;
    assert(Course::read(data.str(),c).empty());
    {
        Course meadow;
        meadow.environment=3;
        meadow.workshop=true;
        meadow.falls={{120,-80,53},{232,-80,53}};
        Garden curtains(606);
        curtains.waterfalls(meadow);
        assert(curtains.m.vertices.size()==2*57*39);
        for(auto& v:curtains.m.vertices) assert(v.paint.rough>.15);
    }
    size_t vertices=0,triangles=0,parts=0;
    auto inspect=[&](const Mesh& m)
    {
        assert(!m.vertices.empty() && m.indices.size()%3==0);
        assert(m.wind.empty() || m.wind.size()==m.vertices.size());
        for(auto w:m.wind)
            assert(std::isfinite(w.x+w.y+w.z) && w.x>=0 && w.z>=0);
        ++parts;
        vertices+=m.vertices.size();
        triangles+=m.indices.size()/3;
        for(auto v:m.vertices)
        {
            assert(std::isfinite(v.p.x+v.p.y+v.p.z+v.u+v.v));
            assert(std::abs(v.n.dot(v.n)-1)<1e-5);
            assert(v.paint.metal>=0 && v.paint.metal<=1 && v.paint.rough>=0 && v.paint.rough<=1);
        }
        for(int i:m.indices) assert(i>=0 && size_t(i)<m.vertices.size());
    };
    for(int season:{0,1})
    {
        Garden palm(1,season);
        palm.palm({10,20,0},300);
        inspect(palm.trunks);
        inspect(palm.fronds);
        assert(palm.trunks.wind.front().x==0);
        assert(palm.trunks.wind.back().x==palm.fronds.wind.front().x);
        assert(palm.trunks.wind.back().y==palm.fronds.wind.front().y);
    }
    for(int x=-512;x<c.finish+400;x+=512)
    {
        Garden part(unsigned(x+555));
        part.coast(c,x,x+512);
        inspect(part.m);
        if(!part.trunks.vertices.empty()) { inspect(part.trunks); inspect(part.fronds); }
        Garden wall(0);
        wall.cliff(c,x,x+512);
        inspect(wall.m);
        Garden turf(0);
        turf.turf(c,x,x+512);
        inspect(turf.m);
    }
    // Two coincident tops used to compete in the depth buffer as the camera moved.
    for(auto shelf:c.shelves)
    {
        Course isolated;
        isolated.shelves.push_back(shelf);
        isolated.beacon=-1000;
        isolated.finish=-2000;
        isolated.profile=c.profile;
        Garden platform(0);
        platform.track(isolated);
        auto& m=platform.m;
        double area=0;
        for(size_t i=0;i<m.indices.size();i+=3)
        {
            Vec a=m.vertices[m.indices[i]].p,b=m.vertices[m.indices[i+1]].p,d=m.vertices[m.indices[i+2]].p;
            if(a.x>=0 && a.z==shelf.z && b.z==shelf.z && d.z==shelf.z)
                area+=std::abs((b-a).cross(d-a).z)*.5;
        }
        assert(std::abs(area-57*(shelf.right-shelf.left))<1e-5);
    }
    Garden sea(606),track(377),vista(26);
    sea.water(c); track.track(c); vista.vista(c);
    inspect(sea.m);inspect(track.m);inspect(vista.m); inspect(vista.peaks); inspect(vista.trunks); inspect(vista.fronds);
    for(int season=1;season<=3;++season)
    {
        Garden weather(990,season),trees(123,season);
        weather.precipitation();
        inspect(weather.m);
        trees.tree({},196);
        // Palm ribs and fruit now share the animated frond mesh.
        if(season==1) inspect(trees.trunks);
        else inspect(trees.m);
        if(season!=3) inspect(trees.fronds);
        if(season==1)
        {
            Garden bolt(782);
            bolt.lightning();
            inspect(bolt.m);
        }
    }
    inspect(courier());inspect(sentinel());inspect(token());inspect(grass());
    inspect(tyre(true));inspect(tyre(false));inspect(rotor());
    std::cout<<parts<<" meshes, "<<vertices<<" vertices, "<<triangles<<" triangles checked\n";
}
