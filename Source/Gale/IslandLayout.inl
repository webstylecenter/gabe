// Authored in continuous Gale world coordinates. A platform and its model
// share the same bounds, clock and trigger, including temporary platforms.
auto device=[&](int kind,double left,double width,double top,double parameter=0,double end=0){
    c.decks.push_back({left,left+width,top,(kind==Lift || kind==LogStream)?end:top,kind,parameter});
};
auto lift=[&](double left,double low,double high,int phase=0){
    device(Lift,left,56,low,phase,high);
};
auto logs=[&](double left,double low,double high){
    for(int i=0;i<5;++i) device(LogStream,left,64,high,96*i,low);
};
auto rock=[&](double x,double bottom,double h){
    device(StepRock,x,44,bottom+h,h);
};
// First canopy and the two hidden galleries.
lift(1158,4,347);
lift(2040,140,377,86);
device(Ceiling, -224,940,470,272);
device(Ceiling,716,158,470,180);
device(Ceiling,1512,388,620,272);
device(Ceiling,2344,610,645,125);
device(Ceiling,3328,490,800,154);
device(Ceiling,2080,272,216,110);
device(9,2112,32,102);
c.largeRings={{2216,71},{7856,-260}};
rock(3260,c.ground(3280),32);
rock(3520,144,32);rock(3590,144,56);rock(3660,144,82);
logs(4416,-308,405);
for(auto& p:c.profile)
{
    if(p.x>=2040 && p.x<=2392)
        p.z=std::min(p.z,38.+std::max({2040.+72-p.x,p.x-2384.,0.})*.8);
    if(p.x>=5344 && p.x<=5488) p.z=-144;
    if(p.x>=7680 && p.x<7904) p.z=80.-180.*(p.x-7680)/224.;
    if(p.x>=7904 && p.x<=8048) p.z=-100;
    if(p.x>8048 && p.x<8208) p.z=-100.+20.*(p.x-8048)/160.;
}
device(DiveRock,5360,112,-144,36);
device(RollFloor,7920,112,-100);
c.boxes.push_back({5384,-345});c.prizes.push_back(4);
c.springMonitor=int(c.boxes.size());
c.boxes.push_back({5416,-345});c.prizes.push_back(6);
c.boxes.push_back({5448,-345});c.prizes.push_back(2);
device(9,7888,32,-226);
lift(8656,-324,94);lift(9024,-265,96,128);
device(FragileLip,9120,96,-44,0,-44);
device(Ceiling,10560,352,400,182);
// The first act-two pool, waterfall and the concealed bubble monitor.
device(Ceiling,11504,416,572,314);
device(Ceiling,13280,376,216,277);
logs(13824,-520,432);
for(auto& p:c.profile)
    if(p.x>=13800 && p.x<=14040)
        p.z-=124*std::clamp(std::min(p.x-13800,14040-p.x)/48.,0.,1.);
device(Ceiling,14016,304,298,243);
device(Ceiling,14848,472,418,267);
device(PitStone,13848,52,c.ground(13874)+38,38);
device(8,14656,128,-458);
lift(16288,-342,14);
device(DashGate,16504,32,c.ground(16520)+224,240);
device(Ceiling,16400,144,424,380);
c.swings={{2960,445},{3392,480},{14672,96},{15104,94},{17648,90},{19664,320}};
c.switches={{17140,c.ground(17140)+5},{17448,-96+5}};
device(FloodGate,17792,48,192,900);
device(Ceiling,17744,112,544,362);
for(int i=0;i<8;++i) device(FlipStep,18032+i*48,48,-90+i*5,15*i);
lift(18820,-170,336);lift(19176,-189,343,128);
device(Ceiling,19424,224,486,187);
// Stagger the rocks by one second per step as they emerge through the spray.
for(int i=0;i<5;++i) device(MistStone,20160+i*70,58,-186+i*78,60*i);
device(FragileLip,20480,96,94,0,94);
device(9,20592,32,416);
device(DashGate,21242,32,728,232);
device(Ceiling,21192,88,1024,296);
c.posts.push_back({c.runway()-48,352});
c.posts.push_back({21186,c.ground(21186)});
foe(Kind::Electric,2696,1408);
foe(Kind::Bloom,7320,798);
foe(Kind::Monkey,9696,349);
