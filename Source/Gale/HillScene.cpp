#include "GaleMode.h"
#include "Hill.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace
{
FVector HillPos(double x,double z,double depth=0) {return FVector(x,depth,z)*4.;}
constexpr double Joint[]={0,27,27,16,16};
// A row of timber bungalows, with separate eaves, slats and shaded verandas.
void Lagoon(Gale::Art::Mesh& m,double x,double y,int index)
{
    using namespace Gale::Art;
    constexpr Paint timber{0x713b24},sunwood{0xc48143},shade{0x203949},teal{0x167978};
    constexpr Paint roofs[]={{0x036e78},{0xaa4426},{0x30506b}};
    Vec base{x,y,-327};
    Paint shutters=index%2 ? teal : Paint{0x983722};
    for(int j=-2;j<=2;++j)
    {
        Vec p=base+right*(j*58.)+front*92;
        m.tube(p-up*158,p+up*30,5,4,timber,9);
        m.tube(p+up*20,p+up*24,5,5,sunwood,9);
        m.beam(p-up*58,p+right*(j>0?-46:46),7,6,sunwood);
        m.beam(p+up*14,p+up*14+right*58,4,4,timber);
    }
    m.box(base,{242,198,12},timber);
    m.box(base+up*55,{174,119,102},sunwood);
    for(double side:{-1.,1.})
    {
        Vec a=base+up*100+right*(side*126);
        Vec b=base+up*193+right*(side*4);
        for(int k=0;k<8;++k)
        {
            Vec u=a+(b-a)*(k/8.),v=a+(b-a)*((k+1)/8.);
            m.quad(u+front*88,v+front*88,v-front*88,u-front*88,roofs[index%3].tint(.85+.07*(k%3)));
            m.beam(u+front*88,u-front*88,4,4,roofs[index%3]);
            m.beam(u+front*89,v+front*89,7,6,ivory);
        }
        Vec post=base+right*(side*88)+front*74;
        m.tube(post,post+up*110,5,4,timber,8);
        Vec window=base+right*(side*52)+up*62+front*61;
        m.box(window,{45,6,52},shutters);
        m.box(window+front*4,{35,3,41},shade);
        for(int j=-2;j<=2;++j) m.box(window+front*6+up*(8.*j),{37,4,2},shutters);
        Vec lamp=post+up*84+front*7;
        m.box(lamp,{8,9,16},core);
        m.box(lamp+up*9,{12,12,4},bronze);
    }
    for(int j=0;j<10;++j)
        m.box(base+up*(109+8.*j),{204.-19*j,130,8},timber.tint(1+.12*(j%2)));
    m.box(base+front*61+up*42,{37,6,80},shade);
    m.box(base+up*193,{12,190,10},ivory);
    if(index%2)
    {
        for(int k=-4;k<=4;++k)
        {
            Vec a=base+right*(k*17.)+front*62+up*91;
            Vec b=a+front*49-up*18;
            Paint canvas=k%2 ? chalk : Paint{0xe76232};
            m.beam(a,b,17,3,canvas);
            m.box(b-up*4,{17,3,9},canvas);
        }
    }
    else
    {
        m.oval(base+front*66+up*136,{17,3,17},shade);
        m.rim(base+front*69+up*136,17,3,ivory);
    }
}
}

void AGaleMode::BuildHill()
{
    using namespace Gale::Art;
    RunnerParts.Reset(); Planks.Reset(); SpringHeads.Reset(); Props.Reset(); Bullets.Reset(); Boss.Reset();
    Lantern=nullptr; LampCore=nullptr;
    TArray<uint8> Bytes;
    if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Courses/Runner.bin"))))
    {
        FMemoryReader Reader(Bytes);
        for(int i=0;i<5;++i)
        {
            uint32 Count=0;
            Reader<<Count;
            if(!Count || Count%3 || Count>200000 || Reader.TotalSize()-Reader.Tell()<28*int64(Count)) break;
            Mesh Part;
            for(uint32 j=0;j<Count;++j)
            {
                float x,y,z,nx,ny,nz;
                uint32 rgb;
                Reader<<x<<y<<z<<nx<<ny<<nz<<rgb;
                Part.vertex({x,y,z-Joint[i]},{nx,ny,nz},Paint{rgb,.46});
                if(j%3==2) Part.tri(j-2,j-1,j);
            }
            if(i==0)
            {
                // Keep the irises readable at gameplay distance without UV wrap seams.
                for(double side:{-1.,1.})
                {
                    Vec eye{5.66,side*2.52,34.4};
                    Part.oval(eye,{.48,1.,2.46},Paint{0x0ba160,.22},16,12);
                    Part.oval(eye+Vec{.25,side*.17,0},{.4,.69,2.1},black,16,12);
                    Part.oval(eye+Vec{.57,side*.31,.89},{.18,.27,.39},ivory);
                }
            }
            RunnerParts.Add(Model(Part));
        }
    }
    auto& c=Run.map;
    if(!c.hill()) return;
    // The monitors hidden in the map's foliage use real palm leaves in
    // front of the screen. Keep the trunk behind the gameplay plane.
    Garden Trees(422);
    auto trees=c.treeSprings;
    for(auto b:c.boxes) if(c.palmBox(b.x)) trees.push_back(b);
    for(auto b:trees)
    {
        double floor=c.ground(b.x);
        for(auto d:c.decks)
            if(d.terrain() && d.left<=b.x && d.right>=b.x && d.a<=b.z-78) floor=std::max(floor,d.a);
        double h=std::max(96.,b.z-floor+12);
        Trees.palm({b.x,11,b.z+7-h},h,true);
    }
    // The palms are rooted behind the ring trail on the upper lane.
    Trees.palm({13282,31,-4},164);
    Trees.palm({13403,30,-4},176);
    Trees.bloom({13336,24,0},39);
    Trees.bloom({13371,25,0},41);
    Model(Trees.m);
    if(!Trees.trunks.indices.empty())
    {
        Model(Trees.trunks,false,PalmBark);
        Model(Trees.fronds,false,PalmLeaves);
    }
    Mesh Static,bedrock;
    for(double origin:{1700.,8150.,9560.,14440.,17740.,21840.,25760.,28200.})
    {
        Mesh hamlet;
        for(int j=0;j<4;++j)
        {
            double depth=795+210*std::cos(j*1.7+origin);
            Lagoon(hamlet,origin+356*j,depth,j);
            Vec p{origin+356*j,depth-102,-330};
            hamlet.beam(p,{p.x,355,-330},32,9,bark);
        }
        for(int j=0;j<21;++j)
        {
            Vec a{origin-100+64*j,355,-330};
            hamlet.box(a,{64,48,7},Paint{0x94582f});
            hamlet.tube(a-up*180,a+up*26,4,4,bark,8);
            hamlet.beam(a+up*19,a+up*19+right*64,3,3,ivory);
        }
        Model(hamlet);
    }
    // Low foreground rigging gives parallax without hiding the running lane.
    for(double start:{-100.,1232.,2224.,6912.,8544.,9200.,14272.,16784.,17888.,20608.,26320.,28480.})
    {
        Mesh fence;
        Vec previous;
        for(int k=0;k<7;++k)
        {
            double x=start+k*93;
            double z=c.ground(x);
            Vec head{x,-82,z-18};
            fence.tube(head-up*123,head,7,5,bark,10);
            for(int j=0;j<3;++j) fence.tube(head-up*(5+j*3),head-up*(3+j*3),6,6,Paint{0xe4c089},10);
            if(k && std::abs(previous.z-head.z)<52)
            {
                Vec last=previous-up*9;
                for(int j=1;j<=10;++j)
                {
                    double t=j*.1;
                    Vec q=previous+(head-previous)*t-up*(9+54*t*(1-t));
                    fence.tube(last,q,1.35,1.35,Paint{0xc99459},6);
                    last=q;
                }
            }
            if(k%3==0)
            {
                Vec p=head+up*9;
                fence.tube(p-up*9,p+up*8,4,4,Paint{0xffbc53,.23,0,3},8);
                fence.tube(p+up*8,p+up*14,7,1,bronze,8);
                for(double s:{-1.,1.}) fence.box(p+right*(s*4),{1.5,6,16},carbon);
            }
            previous=head;
        }
        Model(fence);
    }
    for(auto slope:c.climbs)
    {
        // Keep the passage open on the camera side.
        Mesh arch;
        for(double x=slope.left;x<slope.right;x+=8)
        {
            double end=std::min(x+8,slope.right);
            Vec a{x,54,c.ground(x)},b{end,54,c.ground(end)};
            arch.quad(a-up*12,b-up*12,b+up*112,a+up*112,Paint{0x364850});
            arch.beam(a+up*106,b+up*106,88,10,bark);
            arch.beam(a+up*16+front*2,b+up*16+front*2,4,4,mint);
            if(int(x-slope.left)%48==0)
            {
                arch.tube(a,a+up*108,5,5,bronze);
                arch.beam(a+up*100,a+up*100+front*88,7,7,bronze);
                arch.oval(a+up*94+front*41,{7,9,3},core);
            }
        }
        for(int j=0;j<3;++j)
        {
            Vec tip{slope.left-16.-16*j,0,slope.z+4};
            for(double s:{-1.,1.}) arch.beam(tip,tip+Vec{-10,22*s,0},5,4,mint);
        }
        Model(arch);
    }
    for(auto d:c.decks)
    {
        if(d.terrain())
        {
            Vec a{d.left,0,d.a},b{d.right,0,d.b};
            bool approach=d.left>=11952 && d.right<=12400 && d.a<=64;
            if(approach || d.bank() || (d.type==0 && d.radius>0))
            {
                double bottom=approach?-88.:d.a-d.depth();
                // Use the collision curve at each edge, including the last
                // steep section. End the rock at the lower passage ceiling.
                double step=d.descent()?.5:2.;
                for(double x=d.left;x<d.right;x+=step)
                {
                    double end=std::min(d.right,x+step);
                    Vec p{x,-38,d.height(x,0,0)},q{end,-38,d.height(end,0,0)};
                    Vec back{0,76,0},l{x,-38,bottom},r{end,-38,bottom};
                    bool turf=d.descent()?x<d.right-100:!d.bank() || x<12496;
                    Paint cap=turf ? leaf : Paint{0xb66e39};
                    Static.quad(p,q,q+back,p+back,cap);
                    Static.quad(p-up*6,q-up*6,q,p,turf?leaf:bronze);
                    bedrock.quad(l,r,q-up*6,p-up*6,bark);
                    bedrock.quad(l+back,r+back,r,l,bark);
                    if(x==d.left) bedrock.quad(l+back,l,p,p+back,bark);
                    if(end==d.right) bedrock.quad(r,r+back,q+back,q,bark);
                }
                continue;
            }
            // Vertical end faces prevent seams or protruding corners on inclines.
            Vec side=front*38;
            auto layer=[&](double upper,double lower,Paint paint)
            {
                Vec p=a-up*upper,q=b-up*upper,r=b-up*lower,s=a-up*lower;
                Static.quad(p+side,q+side,q-side,p-side,paint);
                Static.quad(s-side,r-side,r+side,s+side,paint);
                Static.quad(s+side,r+side,q+side,p+side,paint);
                Static.quad(s-side,p-side,q-side,r-side,paint);
                Static.quad(p+side,p-side,s-side,s+side,paint);
                Static.quad(q-side,q+side,r+side,r-side,paint);
            };
            bool cap=false;
            for(auto l:c.loops) if(d.left==l.x-128 && d.right==l.x+128 && d.a==l.elevation+192) cap=true;
            if(cap) continue;
            layer(0,6,leaf);
            layer(6,10,Paint{0x426922});
            layer(10,d.depth(),bark);
            continue;
        }
        int count=d.pieces();
        for(int j=0;j<count;++j)
        {
            Mesh plank;
            if(d.pier())
            {
                double w=d.right-d.left;
                plank.box({0,0,-114},{w,72,220},Paint{0x603826});
                for(int row=0;row<9;++row)
                {
                    int cols=2+(row%2);
                    for(int col=0;col<cols;++col)
                        plank.box({w*((col+.5)/cols-.5),-36,-20.-24*row},
                                  {w/cols-1,5.+(row+col)%3,23},
                                  Paint{0xa46234}.tint(.72+.24*std::sin(col+row*7.)));
                }
                for(double u:{-1.,1.})
                {
                    plank.box({u*(w*.5-4),-40,-116},{5,4,212},bronze);
                    if(d.type==12)
                        for(int k=0;k<4;++k)
                            plank.box({u*(w*.5-4),-43,-21.-42*k},{3,2,12},mint);
                }
                plank.box({0,0,-6},{w,82,7},Paint{0x486727});
                plank.box({0,0,-2},{w,84,5},leaf);
            }
            else if(d.type==1)
            {
                plank.tube({0,-39,-8},{0,39,-8},8,8,Paint{0xb36229},14);
                plank.tube({0,-40,-8},{0,-41,-8},5,5,gold);
            }
            else if(d.type==7)
            {
                // Six independent cliff slices. A recessed foot and alternating
                // stone courses keep the overhang readable from the side.
                double step=(d.b-d.a)/count;
                double u=d.radius<0 ? count-1-j : j;
                for(int row=0;row<2+int(u*.56);++row)
                {
                    double y=36-1.3*row;
                    plank.box({0,0,-13.-16*row},{16,y*2,16},bark);
                    plank.box({0,-y,-13.-16*row},{15.8,4,15.8},
                        Paint{(row+j)%2 ? 0x9f4b24u : 0xd78033u});
                }
                plank.box({0,0,-5},{16,77,5},jade);
                plank.beam({-8,0,-2-step*.5},{8,0,-2+step*.5},78,4,leaf);
            }
            else if(d.type==8)
            {
                plank.tube({-64,0,0},{64,0,0},16,16,bark,18);
                for(double u=-56;u<64;u+=16)
                {
                    plank.tube({u,0,13},{u,0,33},7,0.2,ivory);
                    plank.tube({u-1,0,0},{u+1,0,0},16.5,16.5,gold);
                }
            }
            else if(d.type==9)
            {
                plank.box({0,0,-8},{16,72,16},bark);
                plank.box({0,-36,-8},{15,2,14},j%2 ? Paint{0xd57732} : Paint{0xa04720});
            }
            else if(d.type==10)
            {
                plank.oval({0,0,-17},{21,25,17},Paint{0x795897},8,6);
                plank.oval({-7,-11,-19},{13,17,13},Paint{0x996cad},7,5);
                plank.oval({9,-10,-22},{12,15,10},Paint{0x634584},7,4);
            }
            else
            {
                plank.box({0,0,-12},{64,64,18},steel);
                plank.box({0,0,-2},{64,66,4},leaf);
                plank.box({0,-33,-10},{44,2,3},mint);
            }
            Planks.Add(Model(plank));
            if(d.type==6)
            {
                Mesh chain;
                for(double u=0;u<d.radius;u+=16) chain.rim({0,16,-u},7,2,gold,16);
                chain.oval({0,16,0},{9,9,9},ruby);
                Planks.Add(Model(chain));
            }
        }
    }
    for(auto post:c.posts)
    {
        Vec p{post.x,16,post.z};
        Static.tube(p,p+up*47,4,3,ivory);
        Static.tube(p,p+up*12,8,6,gold);
        Static.rim(p+up*46,10,2,gold);
        Static.oval(p+up*46,{8,8,8},skyBlue);
    }
    for(auto s:c.teeth)
    {
        Static.box({s.x,0,s.z+1},{15,52,4},steel);
        for(double y:{-17.,0.,17.})
            Static.tube({s.x,y,s.z+2},{s.x,y,s.z+32},6,.15,ivory,12);
    }
    for(auto s:c.wallTeeth)
        for(double y:{-17.,0.,17.})
            Static.tube({s.x,y,s.z},{s.x-32,y,s.z},6,.15,ivory,12);
    for(auto s:c.bumpers)
    {
        Static.box({s.x+4,0,s.z+15},{10,52,28},ruby);
        Static.box({s.x-1,0,s.z+15},{3,54,23},ivory);
    }
    for(size_t i=0;i<c.pads.size();++i)
    {
        Vec foot{c.pads[i],0,c.springZ[i]-8};
        Static.tube(foot-up*2,foot+up*2,15,15,steel,20);
        Mesh head;
        auto coil=[](double t){return Vec{8*std::cos(3*Gale::tau*t),8*std::sin(3*Gale::tau*t),2+9*t};};
        for(int j=0;j<48;++j) head.beam(coil(j/48.),coil((j+1)/48.),2,2,alloy);
        head.tube(up*10,up*16,16,16,c.springPower[i]==16 ? ruby : gold,24);
        head.tube(up*16,up*17,16,14,ivory,24);
        SpringHeads.Add(Model(head));
    }
    // Tall flower clusters at the bank and the high steps in recording 1.
    for(double x:{1712.,2119.,3018.,3276.,13888.})
    {
        Vec p{x,28,x==13888 ? 0. : c.ground(x)};
        Static.tube(p,p+up*60,2,1.4,jade);
        for(int j=0;j<5;++j)
            Static.oval(p+up*(12+7*j)+right*(j%2 ? -6 : 6),{7,3,2},leaf);
        Vec centre=p+up*61;
        for(int j=0;j<10;++j)
            Static.oval(centre+spoke(Gale::tau*j/10)*10,{4,2,4},Paint{0xffd534});
        Static.oval(centre+front*2,{8,3,8},Paint{0x5c3614});
    }
    // A flat stone cap over the running arc, with room for the lower lane.
    for(auto l:c.loops)
    {
        double top=l.elevation+2*l.radius;
        Static.box({l.x,0,top-5},{256,76,10},Paint{0x914921});
        for(int j=-8;j<8;++j)
            Static.box({l.x+16*j+8,-38,top-5},{15.9,2,10},j%2 ? bronze : Paint{0xac5b2b});
        for(double sign:{-1.,1.})
            for(int j=0;j<32;++j)
            {
                double offset=4*j+2;
                double h=std::min(86.,l.radius-std::sqrt(std::max(0.,l.radius*l.radius-offset*offset)));
                if(h>10) Static.box({l.x+sign*offset,4,top-(10+h)*.5},{4,62,h-10},bark);
            }
    }
    for(auto s:c.spikes)
    {
        double base=s.z-16;
        Static.box({s.x,0,base+1},{46,60,4},carbon);
        for(int i=-1;i<=1;++i) for(int j=-1;j<=1;++j)
            Static.tube({s.x+15*i,18.*j,base+2},{s.x+15*i,18.*j,base+32},7,.2,ivory);
    }
    Model(Static);
    auto* rock=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_cliff_side.M_cliff_side"));
    if(!bedrock.indices.empty()) Model(bedrock,false,rock);
    // Act 1: the two offset shelves share a rock spine. Keep it behind
    // the playable plane and leave both crumbling ends unsupported.
    Mesh bluff;
    auto terrace=[&](double left,double rightEdge,double low,double high)
    {
        auto face=[&](double x,double z)
        {
            double rim=std::min(x-left,rightEdge-x);
            double ledge=std::clamp((high-z-12)/32.,0.,1.);
            double relief=9*std::sin(.068*x+.023*z)+6*std::cos(.113*z-.035*x)
                         +3*std::sin(.18*x+.21*z);
            return Vec{x,24+ledge*(22+relief)+std::max(0.,18-rim),z};
        };
        for(double x=left;x<rightEdge;x+=8)
        {
            double end=std::min(x+8,rightEdge);
            for(double z=low;z<high;z+=8)
            {
                double h=std::min(high,z+8);
                Vec a=face(x,z),b=face(end,z),p=face(end,h),q=face(x,h);
                bluff.quad(a,b,p,q,bark);
                if(x==left) bluff.quad({x,155,z},a,q,{x,155,h},bark);
                if(end==rightEdge) bluff.quad(b,{end,155,z},{end,155,h},p,bark);
                if(h==high) bluff.quad(q,p,{end,155,h},{x,155,h},bark);
            }
        }
    };
    terrace(16560,16816,-204,-20);
    terrace(15728,16048,48,244);
    terrace(15824,16016,244,340);
    terrace(3760,4024,-48,308);
    terrace(3740,3952,296,420);
    Model(bluff,false,rock);
    // Warm bounce from the sunlit bank into the shadow of the two shelves.
    auto* bounce=NewObject<UPointLightComponent>(Stage.Get());
    bounce->SetupAttachment(Stage->GetRootComponent());
    bounce->SetMobility(EComponentMobility::Movable);
    bounce->SetRelativeLocation(HillPos(3860,308,-123));
    bounce->SetLightColor(FLinearColor(1.f,.84f,.67f));
    bounce->bUseInverseSquaredFalloff=false;
    bounce->SetIntensity(25.f);
    bounce->SetAttenuationRadius(1320);
    bounce->SetCastShadows(false);
    bounce->RegisterComponent();
    // A recessed lip and two banks frame the water behind each bridge.
    // These are scenery only, so the lower lane remains continuous.
    Mesh banks;
    for(auto f:c.falls)
    {
        double top=f.top+8;
        double w=f.width*.5;
        banks.quad({f.x-w-80,193,-600},{f.x+w+80,193,-600},
                   {f.x+w+80,193,top},{f.x-w-80,193,top},bark);
        for(double side:{-1.,1.})
        {
            auto edge=[&](double z,double extra)
            {
                double d=top-z;
                return Vec{f.x+side*(w+extra+5*std::sin(d*.05)+3*std::sin(d*.18)),
                           64+7*std::cos(.061*d+side)+extra*.29,z};
            };
            for(double z=top;z>-584;z-=16)
            {
                auto p=edge(z,0),q=edge(z-16,0);
                Vec a=edge(z,99),b=edge(z-16,99);
                if(side>0) banks.quad(q,b,a,p,bark);
                else banks.quad(b,q,p,a,bark);
            }
        }
    }
    if(!banks.indices.empty()) Model(banks,false,rock);
    for(auto cave:c.grottoes)
    {
        Mesh inset,trim;
        // Close the dead end behind the shield monitor. Overlap the
        // stepped roof and the side wall even at oblique camera angles.
        if(cave.left==16048)
            inset.quad({15984,135,-432},{16369,135,-432},
                       {16369,135,-64},{15984,135,-64},bark);
        // Seal the recessed pocket behind the two near-vertical banks.
        if(c.ground(cave.left-16)>c.ground(cave.left)+64 && c.ground(cave.right+16)>c.ground(cave.right)+64)
        {
            double l=cave.left-32,r=cave.right+32;
            double low=std::min(c.ground(cave.left),c.ground(cave.right))-32;
            inset.quad({l,64,low},{r,64,low},{r,64,cave.z},{l,64,cave.z},bark);
        }
        for(double x=cave.left;x<cave.right;x+=8)
        {
            double end=std::min(cave.right,x+8);
            double ceiling=cave.z;
            for(auto d:c.decks)
                if(d.terrain() && x>=d.left && x<d.right && std::abs(d.a-cave.z)<100)
                    ceiling=d.height(x,0,0);
            if(x>=11952 && x<12784) ceiling=-48;
            if(x>=12976 && x<13512) ceiling=-16;
            if(x>=16560 && x<16816) ceiling=-144;
            if(cave.left==16048) ceiling=-96;
            for(double z=std::floor(std::min(c.ground(x),c.ground(end))/16)*16-32;z<ceiling;z+=16)
            {
                double hi=std::min(ceiling,z+16);
                auto face=[](double u,double h)
                {
                    // Recess the rear wall independently of the continuous player lane.
                    return Vec{u,103+17*std::sin(u*.023)+6*std::sin(u*.093+h*.041)+4*std::cos(h*.14),h};
                };
                inset.quad(face(x,z),face(end,z),face(end,hi),face(x,hi),bark);
            }
            if(int(x-cave.left)%96==48 && ceiling-c.ground(x)>78)
            {
                Vec foot{x,65,c.ground(x)},cap{x,65,ceiling-18};
                trim.tube(foot,cap,9,7,Paint{0x523137},8);
                trim.box(cap,{24,14,9},bronze);
                trim.box(foot+up*10,{23,14,20},Paint{0x704027});
            }
        }
        Model(inset,false,rock);
        if(!trim.indices.empty()) Model(trim);
    }
    for(auto t:c.tunnels)
    {
        if(t.z!=0)
        {
            // Cut the actual swept cross-section out of the rock, including
            // both parallel chutes in act one. Art Y runs away from the camera.
            double low=t.z-(t.right-t.left)-32;
            bool upper=false;
            std::vector<Gale::Point> samples;
            for(auto other:c.tunnels)
            {
                if(!other.z || other.left!=t.left || other.right!=t.right) continue;
                if(other.z<t.z) upper=true;
                for(int j=0;j<=int(other.right-other.left);++j)
                    samples.push_back(Gale::Course::chute(other.left,other.z,j/256.));
            }
            if(!upper)
            {
                Mesh wall,edges;
                double bottom=c.tubeFloor(t.left) ? -640 : low;
                for(double x=t.left;x<t.right;x+=2)
                {
                    double end=x+2,top=c.roof(t,x),next=c.roof(t,end);
                    for(auto other:c.tunnels)
                        if(other.left==t.left && other.z>t.z)
                        {
                            top=std::max(top,c.roof(other,x));
                            next=std::max(next,c.roof(other,end));
                        }
                    auto fill=[&](double a,double b,double h)
                    {
                        if(a>=b) return;
                        for(double z=a;z<b;z+=16)
                        {
                            double hi=std::min(b,z+16);
                            wall.quad({x,-46,z},{end,-46,z},{end,-46,hi==b?h:hi},{x,-46,hi},bark);
                        }
                        // Separate end material avoids stretching front UVs along depth.
                        if(x==t.left || end==t.right)
                        {
                            double u=x==t.left ? x : end;
                            for(double z=a;z<b;z+=16)
                            {
                                double hi=std::min(b,z+16);
                                edges.quad({u,-46,z},{u,-46,hi},{u,48,hi},{u,48,z},
                                    Paint{0x754128}.tint(.88+.12*std::cos(z*.3)));
                            }
                        }
                    };
                    // Each bend reverses X. Union disks along arc length so
                    // the opening also follows the overhang inside the bend.
                    std::vector<std::pair<double,double>> gaps;
                    for(auto p:samples)
                    {
                        double dx=x+1-p.x;
                        if(std::abs(dx)>20) continue;
                        double half=std::sqrt(400-dx*dx);
                        gaps.emplace_back(p.z+3-half,p.z+3+half);
                    }
                    std::sort(gaps.begin(),gaps.end());
                    double cursor=bottom;
                    for(auto gap:gaps)
                    {
                        fill(cursor,gap.first,gap.first);
                        cursor=std::max(cursor,gap.second);
                    }
                    fill(cursor,top,next);
                    edges.quad({x,-46,top},{end,-46,next},{end,48,next},{x,48,top},leaf);
                }
                // Behind the irregular cliff edge, close the line of sight
                // to the ocean without putting geometry across either mouth.
                if(c.tubeFloor(t.left))
                    for(double u:{t.left,t.right})
                    {
                        double cap=c.ground(u)-10;
                        wall.quad({u-26,-25,bottom},{u+26,-25,bottom},
                                  {u+26,-25,cap},{u-26,-25,cap},bark);
                    }
                Model(wall,false,rock);
                Model(edges);
            }
        }
        Model(passage(c,t));
    }
    for(size_t i=0;i<c.boxes.size();++i)
    {
        auto p=c.boxes[i];
        Mesh box;
        box.box({},{30,25,30},steel);
        box.box({0,-13,0},{25,3,23},glass);
        switch(i<c.prizes.size()?c.prizes[i]:6)
        {
        case 2:
            box.box({-6,-16,0},{3,2,14},chalk);
            box.beam({-10,-16,3},{-6,-16,6},2,3,chalk);
            box.box({5,-16,0},{12,2,3},gold);
            box.box({5,-16,0},{3,2,12},gold);
            break;
        case 3:
            box.oval({1,-16,-2},{9,2,5},red);
            box.box({1,-18,-6},{18,2,2},chalk);
            box.box({-3,-18,2},{7,2,5},chalk);
            break;
        case 4:
            box.rim({0,-16,0},8,1.5,Paint{0x39cfff},20);
            box.oval({-3,-16,4},{2,1,2},chalk);
            break;
        case 5:
            for(int j=0;j<5;++j)
            {
                double a=j*Gale::tau/5;
                box.beam({0,-16,0},{9*std::sin(a),-16,9*std::cos(a)},2,3,gold);
            }
            break;
        default: box.rim({0,-16,0},7,2,gold,16);
        }
        auto* prop=Model(box);
        prop->SetRelativeLocation(HillPos(p.x,p.z,c.palmBox(p.x)? -7:0));
        Props.Add(prop);
    }
    Mesh pellet;
    pellet.oval({},{6,6,6},red);
    for(int j=0;j<24;++j) Bullets.Add(Model(pellet));
    Boss.Add(BuildShip());
    Mesh ball,chain;
    ball.oval({},{20,20,20},steel,24,16);
    ball.rim({0,-14,0},14,2,copper);
    chain.rim({},4,1.8,steel,12,6);
    Boss.Add(Model(ball));
    for(int j=0;j<5;++j) Boss.Add(Model(chain));
    Lantern=NewObject<UPointLightComponent>(Stage.Get());
    Lantern->SetupAttachment(Stage->GetRootComponent());
    Lantern->SetMobility(EComponentMobility::Movable);
    Lantern->SetLightColor(FLinearColor(1,.66f,.32f));
    Lantern->SetIntensity(6700);
    Lantern->SetAttenuationRadius(990);
    Lantern->SetSourceRadius(12);
    Lantern->SetCastShadows(true);
    Lantern->SetCastRaytracedShadows(ECastRayTracedShadow::Enabled);
    Lantern->RegisterComponent();
    Mesh lamp;
    lamp.oval({},{2.5,2.5,2.5},Paint{0xffd787,.2,0,9},16,12);
    LampCore=Model(lamp);
    LampCore->SetCastShadow(false);
}

void AGaleMode::PresentHill(FVector Feet,double Pitch,double Time,bool Show)
{
    using namespace Gale;
    double pace=std::min(1.,std::abs(Run.vx)/6.);
    double phase=Run.rotation*.029;
    bool braking=Run.skid && Run.grounded && Run.map.hill();
    if(braking) phase=.98;
    double bob=pace*std::abs(std::sin(phase))*3+.44*std::sin(Time*3);
    FRotator root(Pitch,0,0);
    for(int i=0;i<RunnerParts.Num();++i)
    {
        auto* limb=RunnerParts[i].Get();
        limb->SetVisibility(Show && RunnerParts.Num()==5);
        if(!Show) continue;
        double swing=i==0 ? (braking ? -19. : -pace*13) : (i%2?1.:-1.)*(i<3?-49.:61.)*std::sin(phase)*pace;
        if(i==1 || i==2) swing-=pace*32;
        FQuat orient=root.Quaternion()*FRotator(0,Run.facing>0?27:153,0).Quaternion()
            *FRotator(swing,0,0).Quaternion();
        limb->SetRelativeLocationAndRotation(Feet+root.RotateVector(HillPos(0,Joint[i]+bob+(i>=3 ? 5.*pace*std::max(0.,(i==3?1.:-1.)*std::cos(phase)) : 0.))),orient);
    }
    auto& c=Run.map;
    if(!c.hill()) return;
    bool lit=Run.underground();
    Lantern->SetVisibility(lit);
    LampCore->SetVisibility(lit);
    if(Run.chuteIndex>=0)
    {
        auto p=Run.chuteAhead(23);
        Lantern->SetIntensity(16500);
        Lantern->SetRelativeLocation(Feet+HillPos(p.x-Run.x,p.z-Run.z,15));
    }
    else
    {
        Lantern->SetIntensity(6700);
        Lantern->SetRelativeLocation(Feet+HillPos(23*Run.facing,Run.rolling?21:42,32));
    }
    LampCore->SetRelativeLocation(Lantern->GetRelativeLocation());
    int k=0;
    for(size_t i=0;i<c.decks.size();++i)
    {
        auto d=c.decks[i];
        if(d.terrain()) continue;
        int count=d.pieces();
        for(int j=0;j<count;++j)
        {
            double at=d.left+(d.right-d.left)*(j+.5)/count;
            double px=at+d.shift(Run.ticks),pz=Run.deckTop(i,px);
            // Match the interpolation used for the player's feet.
            double frame=std::clamp(Time*60.,double(Run.ticks)-1.,double(Run.ticks));
            if(d.type==2 || d.type==3 || d.type==6 || d.type==12)
            {
                px=at+d.shift(frame);
                pz=d.height(at,frame,0);
            }
            auto* part=Planks[k++].Get();
            int age=Run.fallTime(i,px);
            part->SetVisibility(age<82);
            if(d.type==9)
            {
                px=d.left+8+(j/4)*16;
                pz-=(j%4)*16;
                if(age>=0) {px+=(j%2?1:-1)*age*2.;pz+=age*(4-j%4);}
            }
            if(d.type==8)
            {
                pz-=16;
                part->SetRelativeRotation(FRotator(0,0,d.spikePhase(Run.ticks)*45.-22.5));
            }
            // Broken columns tumble behind the runner as the lane opens.
            part->SetRelativeLocation(HillPos(px,pz,d.type==9 && age>=0 ? -62. : 0.));
            if(d.type==6)
                Planks[k++]->SetRelativeLocationAndRotation(HillPos(at,d.a-8),FRotator(FMath::RadiansToDegrees(d.angle(frame)),0,0));
        }
    }
    for(int i=0;i<SpringHeads.Num();++i)
    {
        double t=Run.ticks-Run.springTick;
        double extension=i==Run.springIndex ? std::max(0.,1.-std::abs(t-4.)/7.) : 0.;
        SpringHeads[i]->SetRelativeLocation(HillPos(c.pads[i],c.springZ[i]-8));
        SpringHeads[i]->SetRelativeScale3D(FVector(1,1,1+extension));
    }
    for(int i=0;i<Props.Num();++i)
    {
        Props[i]->SetVisibility(!Run.opened[i]);
        auto b=c.boxes[i];
        Props[i]->SetRelativeLocation(HillPos(b.x,b.z+Run.boxRise(i),c.palmBox(b.x)?-7:0));
    }
    for(int i=0;i<Bullets.Num();++i)
    {
        bool active=i<int(Run.shots.size()) && !Run.shots[i].delay;
        Bullets[i]->SetVisibility(active);
        if(active) Bullets[i]->SetRelativeLocation(HillPos(Run.shots[i].p.x,Run.shots[i].p.z));
    }
    for(int i=0;i<Boss.Num();++i)
    {
        bool ship=i==0;
        bool show=ship ? Run.arenaTime && Run.defeat<350 && (!Run.health || Run.hitDelay%6<4)
                       : Run.arenaTime>280 && Run.health>0;
        Boss[i]->SetVisibility(show);
        auto p=ship ? Run.craft() : Run.chainPoint(i==1?96:(i-2)*16);
        Boss[i]->SetRelativeLocation(HillPos(p.x,p.z));
    }
}
