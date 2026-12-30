#pragma once
#include "Sunbreak.h"

namespace Gale
{
// Map pixels, measured from the top left of each supplied act. Both acts
// meet on one continuous track. Keep the lower Knuckles entrance out.
inline Course jungleCourse()
{
    Course c;
    c.name="Angel Island";
    c.jungle=true;
    c.second=11744;
    c.beacon=7168;
    auto passage=[&](double x,double y,int chunks,int exitTile)
    {
        Course::Passage path;
        auto put=[&](double dx,double dy){
            Point p{x+dx,880-y-dy};
            double s=0;
            if(!path.line.empty())
            {
                auto a=path.line.back();
                s=path.distance.back()+std::hypot(p.x-a.x,p.z-a.z);
            }
            path.line.push_back(p);path.distance.push_back(s);
        };
        // The elbow doubles back in X. Subdivide a smooth S bend by arc length.
        for(int i=0;i<=96;++i)
        {
            double u=i/96.;
            put(-64+192*u+84*std::sin(tau*u),112+128*(1-std::cos(u*tau*.5)));
        }
        for(int i=1;i<=chunks*16;++i)
        {
            double offset=8.*i;
            double wave=i<=(chunks-std::min(2,chunks))*16 ? 32*(1-std::cos(tau*offset/256)) : 0.;
            put(128+offset,368-wave);
        }
        for(int i=1;i<=16;++i)
            put(128+chunks*128+8*i,368-(exitTile==0x6a ? 96:0)*(.5-.5*std::cos(tau*i/32)));
        c.passages.push_back(std::move(path));
    };
#include "AngelData.inl"
    // AIZ's tree uses a sinusoidal X offset while gaining a quarter pixel
    // of altitude per unit of travel. Two revolutions connect the two banks.
    // A.I.R. scrolls the same terrain during the blimp sequence. Unroll it
    // into distinct coordinates so checkpoints and bombs share one clock.
    constexpr double chaseExtra=8640;
    c.bridgeX+=chaseExtra;
    c.finish=c.bridgeX+208;
    Course::Passage tree;
    tree.spiral=true;
    for(int i=0;i<=1024;i+=4)
    {
        tree.line.push_back({6496+112*std::sin(tau*i/512.),-40+i*.25});
        tree.distance.push_back(i);
    }
    c.passages.push_back(std::move(tree));
    double ox=-160, baseline=952;
    auto point=[&](double x,double y){return Point{ox+x,baseline-y};};
    auto floor=[&](std::initializer_list<Point> keys){
        for(auto key:keys)
        {
            auto p=point(key.x,key.z);
            if(!c.profile.empty())
            {
                auto a=c.profile.back();
                for(double x=a.x+8;x<p.x;x+=8)
                {
                    double t=(x-a.x)/(p.x-a.x);
                    c.profile.push_back({x,a.z+(p.z-a.z)*t*t*(3-2*t)});
                }
            }
            c.profile.push_back(p);
        }
    };
    auto ledge=[&](double x,double end,double y,int type=11,double drop=0){
        c.decks.push_back({ox+x,ox+end,baseline-y,baseline-y-drop,type});
    };
    auto loop=[&](double x,double y,double r){
        c.loops.push_back({ox+x,r,baseline-y});
        ledge(x-128,x+128,y-2*r);
    };
    auto spring=[&](double x,double y,int power=12){
        c.pads.push_back(ox+x);c.springZ.push_back(baseline-y);c.springPower.push_back(power);
    };
    auto box=[&](double x,double y,int prize){c.boxes.push_back(point(x,y-15));c.prizes.push_back(prize);};
    auto foe=[&](Kind kind,double x,double y){c.guards.push_back(x+ox);c.foes.push_back({kind,baseline-y});};
    auto post=[&](double x,double y){c.posts.push_back(point(x,y));};
    auto thorn=[&](double x,double y){c.spikes.push_back(point(x,y-16));};
    auto fall=[&](double x,double top,double w){c.falls.push_back({ox+x,baseline-top,w});};
    auto vine=[&](double x,double y,double end,double drop){
        c.vines.push_back({x+ox,end+ox,baseline-y,baseline-y-drop,11});
    };
    floor({{-416,952},{768,952},{976,888},{1304,1016},{1400,1016},{1520,952},{1792,952},
        {2016,896},{2112,856},{2336,856},{2592,896},{2720,1104},{2960,1104},{3220,992},
        {3504,992},{3750,1088},{4080,1088},{4310,1144},{4544,1144},{4704,1256},
        {4896,1256},{5088,1136},{5408,1136},{5696,1056},{5920,1056},{6176,944},
        {6368,992},{6656,992},{6784,992},{7088,736},{7520,736}});
    // The start of the second screenshot overlaps the last 416 px of the first.
    // The burned portion of act one already uses the new water datum.
    baseline=880;
    floor({{7808,800},{8016,800},{8368,960},{8672,960},{8872,1272},{8984,1272},
        {9384,944},{9632,944},{9872,1016},{10096,1016},{10240,1072},{10512,1072},
        {10784,1256},{10944,1256},{11232,880},{11808,880}});
    baseline=952;
    ledge(1184,1312,600);ledge(2240,2656,600,11,-72);ledge(2656,3056,528);
    ledge(3056,3136,528,11,-56);ledge(3136,3584,472);
    ledge(3584,3904,472);ledge(3648,3872,808);ledge(3872,4208,808,11,-48);
    ledge(4208,4496,760);ledge(4496,4752,760,1);ledge(4752,5024,760);
    ledge(5024,5216,760,11,48);ledge(5216,5416,808,11,-112);ledge(5416,5624,696,11,-8);
    ledge(5216,5376,496);ledge(5872,6000,688,11,128);ledge(6320,6656,816,11,176);
    ledge(6656,7088,736);
    loop(3968,1088,88);loop(5760,688,88);loop(6144,816,88);
    ledge(5624,5872,688);ledge(6000,6320,816);
    fall(4608,80,252);
    vine(3904,368,4928,256);
    spring(3072,992,16);spring(3664,1080,12);spring(4640,1180,16);
    spring(5104,760,12);spring(5464,1136,16);spring(6016,1080,12);
    post(4208,760);post(5240,496);
    box(1200,600,3);box(1232,600,6);box(1944,920,8);box(2416,600,5);
    box(3888,808,6);
    thorn(2432,874);thorn(3584,472);thorn(3696,472);thorn(4580,1160);
    foe(Kind::Ambush,1376,848);foe(Kind::Crawler,2384,850);foe(Kind::Wasp,3408,372);
    foe(Kind::Crawler,5416,688);foe(Kind::Ambush,5568,880);foe(Kind::Fish,4752,1192);
    baseline=880;
    ledge(7808,7904,800,11,-84);ledge(7904,8496,716);ledge(8496,8608,716,11,68);
    ledge(8608,8992,784);ledge(8992,9280,784,1);ledge(9280,9432,784);ledge(9432,9632,784,11,160);
    ledge(9936,10016,976,3);ledge(10416,10608,1056);ledge(10864,11136,848);ledge(11136,11232,848,11,32);
    loop(10368,1072,88);
    fall(8776,448,384);fall(9696,568,640);
    vine(9344,696,10048,176);
    spring(10768,1256,16);
    post(7904,800);post(8576,960);post(9712,950);post(10720,1232);
    box(8464,716,7);box(9232,784,6);box(10448,1056,3);box(11104,848,5);
    thorn(8048,792);thorn(10176,1050);
    foe(Kind::Wasp,9304,806);foe(Kind::Fish,9552,1096);foe(Kind::Crawler,9968,1000);
    foe(Kind::Crab,10704,1192);foe(Kind::Wasp,11024,780);
    ox=7008+0x1080;
    floor({{704,880},{896,1136},{2048,1136},{2208,1256},{2448,1256},{2560,1352},
        {2816,1352},{3008,1256},{3344,1256},{3592,1440},{3904,1440},{4192,1272},
        {4928,1272},{5248,1136},{5312,1136},{5504,1392},{5760,1392},{5920,1496},
        {6224,1496},{6480,1392},{6736,1392},{6992,1472},{7168,1472},{7440,1216},
        {7600,1216},{7824,1360},{8032,1360},{8240,1504},{8464,1504},{8704,1280},
        {8832,1280},{9088,1008},{9336,1008},{9472,896},{9736,608},{9968,368},
        {10048,368},{10240,624},{12032,624},{12160,528},{14352,528},{14512,528},{15600,528}});
    ledge(2272,2560,464);
    ledge(2448,2560,1256,11,8);ledge(2560,2768,1264,RopeBridge);ledge(2768,3008,1264,11,-8);
    ledge(2720,2976,1008);ledge(2976,3024,1008,11,-64);ledge(3024,3312,944);ledge(3408,3744,1120,3);
    ledge(3952,4184,864);ledge(4184,4576,864,11,48);ledge(4576,4936,912);ledge(4936,5112,912,11,208);
    ledge(5112,5248,1120,11,16);ledge(5936,6224,976);
    ledge(5824,5968,528);ledge(6368,6704,512);ledge(6656,6912,816);
    ledge(6224,6656,976,11,-160);
    spring(6048,976,16);spring(6576,846,14);
    ledge(6912,7360,816,11,16);ledge(7360,7808,832,11,112);
    ledge(8448,8624,1088,11,-192);ledge(8624,8864,896);ledge(8864,9088,896,11,112);spring(8776,896,14);ledge(8928,9152,528);
    ledge(9152,9472,528,1);ledge(9472,9792,528);ledge(9792,9968,528,11,-160);
    ledge(14352+chaseExtra,14512+chaseExtra,528,1);
    loop(7936,944,100);loop(8320,1088,100);
    ledge(7808,8064,944);ledge(8064,8192,944,11,144);ledge(8192,8448,1088);
    fall(2624,336,128);fall(9184,192,448);fall(14624+chaseExtra,-64,672);
    vine(2976,736,1024+2976,256);vine(8992,272,9632,160);
    spring(2432,1256,16);spring(2800,1008,16);spring(2848,1340,16);spring(3968,1432,16);ledge(3872,4064,1040);spring(3904,1040,12);spring(5088,1360,16);
    spring(5824,1424,16);ledge(5808,5936,1120,11,-144);spring(6448,1392,16);spring(6848,1432,16);spring(7616,1216,16);
    spring(8640,1320,16);spring(9408,1032,16);
    post(2752,1008);post(4424,1272);post(5840,1392);post(7808,832);post(9440,1136);post(12208,528);post(13568+chaseExtra,528);
    box(2960,1008,9);box(3456,1120,6);box(4368,1272,3);box(5520,1216,4);
    box(6064,1496,6);box(6496,512,2);box(6912,1392,5);box(7904,832,8);
    box(9712,528,6);box(12256,528,3);
    box(14280+chaseExtra,528,7);post(14064+chaseExtra,528);
    post(-312,baseline-c.ground(ox-312));
    for(double x:{14104.,14136.,14168.,14200.}) c.trail.push_back(point(x+chaseExtra,494));
    thorn(3176,1256);thorn(3904,1440);thorn(4704,1272);thorn(5456,1392);
    thorn(6272,1496);thorn(7344,848);thorn(8608,1392);thorn(9344,528);
    for(double x:{2960.,3344.,4592.,7728.,9216.,9840.,12736.})
        foe(Kind::Crawler,x,baseline-c.ground(ox+x)-16);
    for(double x:{2704.,3696.,4616.,6832.,7168.,8992.,9136.})
        foe(Kind::Wasp,x,baseline-c.ground(ox+x)-88);
    foe(Kind::Crab,7808,816);foe(Kind::Ambush,9632,448);
    #include "IslandLayout.inl"
    std::sort(c.trail.begin(),c.trail.end(),[](Point a,Point b){return a.x<b.x;});
    // Anchor each prop to the nearest stationary surface on its own lane.
    auto surface=[&](double x,double target)
    {
        double base=c.ground(x),best=base;
        for(auto d:c.decks)
        {
            if(d.type!=11 || x<d.left || x>d.right) continue;
            double top=d.height(x,0,0);
            if(top>=base && std::abs(top-target)<std::abs(best-target)) best=top;
        }
        return best;
    };
    for(auto& s:c.spikes) s.z=surface(s.x,s.z-16)+16;
    for(auto& b:c.boxes)
        if(!c.pit(b.x)) b.z=surface(b.x,b.z-15)+15;
    for(auto& p:c.posts) p.z=surface(p.x,p.z);
    for(size_t i=0;i<c.pads.size();++i) c.springZ[i]=surface(c.pads[i],c.springZ[i]);
    for(auto& ring:c.trail)
    {
        bool carried=false;
        for(auto& path:c.passages)
            if(!path.spiral && ring.x>=path.line.front().x && ring.x<=path.line.back().x)
            {
                double nearest=1e9, original=ring.z;
                for(auto p:path.line)
                    if(double d=std::hypot(p.x-ring.x,p.z+17-original);d<nearest)
                    {nearest=d;ring.z=p.z+17;}
                carried=true;
                break;
            }
        if(carried) continue;
        double base=c.ground(ring.x);
        for(auto d:c.decks)
            if(ring.x>=d.left && ring.x<=d.right && d.height(ring.x,0,0)<ring.z)
                base=std::max(base,d.height(ring.x,0,0));
        if(c.pit(ring.x)) continue;
        if(ring.z>base+210) ring.z=base+64;
        ring.z=std::max(ring.z,base+22);
    }
    return c;
}
}
