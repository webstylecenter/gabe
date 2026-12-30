// The broken trunk supports the coconut thrower over the checkpoint slope.
Static.tube({21006,43,222},{20992,39,604},18,10,bark);
Static.tube({20996,39,577},{20910,4,563},9,4,bark);
Static.tube({20928,4,566},{20928,0,544},2,2,bronze);
for(int j=0;j<7;++j)
    Static.tube({20992,39,600},{20992+68*std::cos(j*2.7),39+54*std::sin(j*2.7),576.+10*j},11,.3,bronze,6);
for(double s:{-1.,1.})
    for(int j=0;j<3;++j)
        Static.beam({13979.+j*4,32,-570.+j*18},{13988.+j*4+s*6,32,-578.+j*18},4,4,core);
for(int j=0;j<60;++j)
{
    auto a=Run.bend(j/60.),b=Run.bend((j+1)/60.);
    Static.beam({a.x,19,a.z-4},{b.x,19,b.z-4},22,7,bronze);
    Static.beam({a.x,6,a.z-4},{b.x,6,b.z-4},2,2,j%5?gold:core);
}
for(double s:{-1.,1.})
{
    Static.beam({19926,s*25,-15},{19970,s*25,1},6,6,copper);
    for(int j=0;j<3;++j) Static.beam({19930.+j*13,s*25,-12.+j*5},{19936.+j*13,s*25,-10.+j*5},7,7,core);
}
// Pool cross-sections share their waterline with the swimming simulation.
auto* waterMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_IslandPool.M_IslandPool"));
if(waterMat)
{
    for(double start:{4420.,8624.,13016.,c.drainLeft,c.drainRight})
    {
        double end=start==4420?4950:start==8624?9060:start==13016?c.drainLeft:start==c.drainLeft?c.drainRight:20880;
        double level=c.waterLevel(start,0);
        Mesh sheet;
        sheet.mapped=true;
        sheet.quad({start,-54,-820},{end,-54,-820},{end,-54,level+6},{start,-54,level+6},foam);
        for(auto& v:sheet.vertices) {v.u=(v.p.x-start)/64.;v.v=(level-v.p.z)/64.;}
        auto* surface=Model(sheet,false,waterMat);
        surface->SetCastShadow(false);
        if(start==c.drainLeft) Pool=surface;
    }
}
auto place=[&](Mesh& shape,Gale::Point p){
    auto* part=Model(shape);
    part->SetRelativeLocation(HillPos(p.x,p.z));
    Features.Add(part);
};
for(auto p:c.largeRings)
{
    Mesh ring;
    ring.rim({},23,5,gold,48,12);
    ring.rim({0,-4,0},22,1.3,core,48);
    place(ring,p);
}
Mesh coil;
coil.tube({0,0,0},{0,0,11},12,12,steel);
coil.tube({0,0,10},{0,0,15},17,17,ruby);
coil.tube({0,0,15},{0,0,17},16,16,gold);
place(coil,{5416,-360});
Model(coil)->SetRelativeLocation(HillPos(8000,-298));
Mesh sign;
sign.tube({},{0,0,78},3,3,gold);
sign.box({0,0,61},{52,8,36},gold);
for(int a=0;a<6;++a) for(int b=0;b<4;++b)
    sign.box({8.*a-20,-5,49.+8*b},{8,2,8},(a+b)%2?ivory:carbon);
place(sign,{c.finish,c.ground(c.finish)});
for(auto p:c.switches)
{
    Mesh button;
    button.tube({0,0,-7},{0,0,0},23,22,steel);
    button.tube({},{0,0,7},18,16,red);
    button.tube({0,0,7},{0,0,9},16,16,core);
    place(button,p);
}
for(auto p:c.swings)
{
    Mesh rope;
    rope.tube({},{0,0,-152},2,2,bronze);
    for(int a=0;a<10;++a) rope.oval({0,0,-15.*a},{3,3,4},jade);
    rope.rim({0,0,-150},9,2.6,gold);
    rope.tube({-13,0,-155},{13,0,-155},3,3,mint);
    place(rope,p);
}
for(double a:{5360.,7824.})
{
    double b=a==5360?5472:8032,z=a==5360?-360:-298;
    Static.box({(a+b)/2,0,z-180},{b-a,76,360},bark);
    Static.box({(a+b)/2,0,z-3},{b-a,78,6},bronze);
    Static.box({(a+b)/2,48,z+97},{b-a,8,194},Paint{0x321620});
}
for(double a=7824;a<7920;a+=8)
{
    double z=c.ground(a+4);
    Static.box({a+4,0,(z-207)/2},{8,76,z+207},bark);
    Static.box({a+4,0,z-3},{8,77,6},leaf);
}
for(auto p:c.boxes) if(std::abs(p.x-14192)<2)
    for(double s:{-1.,1.}) for(int j=0;j<6;++j)
        Static.tube({p.x+s*19,-24,p.z-14},{p.x+s*(6+j*4),-28,p.z+6+9*std::sin(j*3.4)},5,.2,leaf.tint(.5+j*.1),6);
