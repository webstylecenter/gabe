// Exports a small test view from the same functions used by the game.
// Run from project root. Preview uses Blender's own lighting and materials.
#include "../Source/Gale/Studio.h"
#include <iostream>
#include <fstream>
#include <cassert>
#include <map>
#include <tuple>

using namespace Gale;
using namespace Gale::Art;
using Key=std::tuple<uint32_t,double,double,double>;
std::map<Key,int> palette;
std::ofstream obj,mtl;
int start=1;
int main(int argc,char** argv)
{
    Course map;
    std::ifstream file("Content/Courses/Sunbreak.gale");
    std::ostringstream data;
    data<<file.rdbuf();
    if(auto error=Course::read(data.str(),map);!error.empty()) {std::cerr<<error;return 1;}
    double x=argc>1 ? std::atof(argv[1]) : 2900;
    obj.open("Coast.obj");mtl.open("Coast.mtl");
    obj<<"mtllib Coast.mtl\n";
    auto write=[](const Mesh& m,Vec offset=Vec{},double angle=0.)
    {
        auto rotate=[&](Vec p){return Vec{p.x*std::cos(angle)-p.z*std::sin(angle),p.y,p.x*std::sin(angle)+p.z*std::cos(angle)};};
        int prev=-1;
        obj<<"o Geo"<<start<<"\n";
        for(auto v:m.vertices)
        {
            Vec p=rotate(v.p)+offset,n=rotate(v.n);
            assert(std::isfinite(p.x+p.y+p.z+n.x+n.y+n.z));
            obj<<"v "<<p.x<<" "<<p.y<<" "<<p.z<<"\nvn "<<n.x<<" "<<n.y<<" "<<n.z<<"\n";
        }
        for(size_t i=0;i<m.indices.size();i+=3)
        {
            for(int j=0;j<3;++j) assert(size_t(m.indices[i+j])<m.vertices.size());
            auto col=m.vertices[m.indices[i]].paint;
            auto [it,newKey]=palette.emplace(Key{col.rgb,col.rough,col.metal,col.glow},int(palette.size()));
            int id=it->second;
            if(newKey)
            {
                mtl<<"newmtl M"<<id<<"\nKd ";
                for(int bit:{16,8,0}) mtl<<std::pow(((col.rgb>>bit)&255)/255.,2.2)<<" ";
                mtl<<"\nPr "<<col.rough<<"\nPm "<<col.metal<<"\nKe ";
                for(int bit:{16,8,0}) mtl<<col.glow*std::pow(((col.rgb>>bit)&255)/255.,2.2)<<" ";
                mtl<<"\n";
            }
            if(prev!=id) obj<<"usemtl M"<<id<<"\n";
            prev=id;
            obj<<"f";
            for(int j=0;j<3;++j) obj<<" "<<start+m.indices[i+j]<<"//"<<start+m.indices[i+j];
            obj<<"\n";
        }
        start+=int(m.vertices.size());
    };
    Garden vista(26),sea(606),path(377);
    vista.vista(map); sea.water(map); path.track(map);
    write(vista.m); write(vista.trunks); write(vista.fronds); write(vista.peaks); write(sea.m); write(path.m);
    for(int i=-512;i<map.finish+400;i+=512)
    {
        Garden part(unsigned(i+555));
        part.coast(map,i,i+512);
        part.turf(map,i,i+512);
        part.cliff(map,i,i+512);
        if(std::abs(x-i-256)<1050) { write(part.m); write(part.trunks); write(part.fronds); }
    }
    for(int i=-1;i<map.finish/1180+1;++i)
    {
        double a=1180*i+237,z=map.ground(a)+318;
        Mesh pole;
        pole.tube({a,948,-480},{a,948,z},23,10,ivory);
        write(pole);write(rotor(),{a,918,z},.37);
    }
    for(auto p:map.trail)
        if(std::abs(p.x-x)<850 && (x==2900 || p.x>x+21)) write(token(),{p.x,0,p.z});
    for(double g:map.guards)
        if(std::abs(x-g)<750) write(sentinel(),{g,0,map.ground(g)+19});
    double pilot=x==2900 ? 2736 : x;
    Vec position{pilot,0,map.ground(pilot)+17};
    write(courier(),position);write(tyre(false),position-up*7);
    for(int i=-240;i<=240;i+=72)
        write(grass(),{pilot+i,-45,map.ground(pilot+i)-6});
    std::cout<<start-1<<" vertices; "<<palette.size()<<" shades\n";
}
