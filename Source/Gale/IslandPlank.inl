// All models are local to the middle of the collision surface.
double w=d.right-d.left,h=d.depth();
if(d.type==Gale::Ceiling)
{
    bool burnt=d.left>c.beacon;
    Paint shade=burnt?Paint{0x512d20}:Paint{0x104730};
    Paint edge=burnt?Paint{0xc57b24}:Paint{0x64af35};
    plank.box({0,0,-h*.5},{w,76,h},shade);
    for(double a=-w*.5+9;a<w*.5;a+=19)
    {
        double f=std::sin(a*43);
        plank.oval({a,-36,12-h},{16,9,16+4*f},shade.tint(1.6+.5*f),8,6);
        for(double z=15;z<h;z+=23)
        {
            double q=std::sin(z*13+a);
            Vec p{a,-45,-z};
            for(double s:{-1.,1.})
                plank.tube(p,p+Vec{s*(9+q*4),-4,17+5*f},5,.3,edge.tint(.68+.28*q+s*.08),5);
        }
        if(f>.8) plank.tube({a,-32,-h},{a+6,-30,-h-34*f},1.6,.2,edge,6);
    }
}
else if(d.type==Gale::DashGate || d.type==Gale::FloodGate)
{
    bool lock=d.type==Gale::FloodGate;
    plank.box({0,0,-h*.5},{w-4,60,h},lock?carbon:bark);
    for(double z=-16;z>-h;z-=32)
    {
        plank.box({0,-31,z},{w,7,30},lock?steel:bronze);
        for(double s:{-1.,1.})
            plank.beam({-9,-36,z+s*9},{7,-36,z},3,4,lock?mint:core);
    }
    for(double s:{-1.,1.}) plank.box({s*(w*.5-2),-36,-h*.5},{4,5,h},lock?gold:copper);
}
else if(c.mine() && d.type==Gale::Shuttle)
{
    plank.box({0,6,-w*.5},{w,56,w},bark);
    for(int n=0;n<5;++n)
        plank.box({(n-2)*w*.2,-23,-w*.5},{w*.19,3,w},Paint{0xac652e}.tint(1-.08*(n%3)));
    for(double sign:{-1.,1.}){
        plank.box({sign*(w*.5-3),-26,-w*.5},{6,5,w},bronze);
        plank.box({0,-26,-w*.5+sign*(w*.5-3)},{w,5,6},bronze);
        plank.beam({sign*(w*.5-6),-27,-6},{-sign*(w*.5-6),-27,6-w},4,6,Paint{0xe8974a});
    }
}
else if(d.type==Gale::Shuttle || d.type==Gale::LogStream || d.type==Gale::FlipStep || d.type==Gale::Lift)
{
    for(double y:{-21.,0.,21.})
        plank.tube({-w*.5,y,-10},{w*.5,y,-10},10,10,Paint{0xa55b28},12);
    for(double s:{-1.,1.}) plank.box({s*(w*.5-6),0,-10},{5,65,21},d.type==Gale::FlipStep?gold:bronze);
    if(d.type==Gale::Lift)
        for(double s:{-1.,1.}) plank.beam({0,-34,-6},{10*s,-34,-14},3,3,mint);
}
else
{
    int cols=w>80?3:1;
    for(int col=0;col<cols;++col)
    {
        double a=w*((col+.5)/cols-.5);
        plank.oval({a,0,-h*.5},{w*.54/cols,37,h*.52},Paint{0x78667c},9,6);
        plank.oval({a-4,-23,-h*.38},{w*.36/cols,15,h*.37},Paint{0xaba2ac},7,5);
        plank.beam({a-6,-37,-h*.25},{a+4,-39,-h*.5},2,2,carbon);
        plank.beam({a+4,-39,-h*.5},{a-2,-36,-h*.78},2,2,carbon);
    }
}
