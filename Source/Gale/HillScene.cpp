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
}

void AGaleMode::BuildHill()
{
    using namespace Gale::Art;
    RunnerParts.Reset(); Planks.Reset(); Props.Reset(); Bullets.Reset(); Boss.Reset();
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
            if(!d.type && d.left<=b.x && d.right>=b.x && d.a<=b.z-78) floor=std::max(floor,d.a);
        double h=std::max(96.,b.z-floor+12);
        Trees.palm({b.x,11,b.z+7-h},h,true);
    }
    if(!Trees.trunks.indices.empty())
    {
        Model(Trees.trunks,false,PalmBark);
        Model(Trees.fronds,false,PalmLeaves);
    }
    Mesh Static;
    for(auto d:c.decks)
    {
        if(!d.type)
        {
            Vec a{d.left,0,d.a},b{d.right,0,d.b};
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
            layer(0,6,leaf);
            layer(6,10,Paint{0x426922});
            layer(10,d.depth(),bark);
            continue;
        }
        int count=d.type==1 ? int((d.right-d.left)/16) : 1;
        for(int j=0;j<count;++j)
        {
            Mesh plank;
            if(d.type==1)
            {
                plank.tube({0,-39,-8},{0,39,-8},8,8,Paint{0xb36229},14);
                plank.tube({0,-40,-8},{0,-41,-8},5,5,gold);
            }
            else
            {
                plank.box({0,0,-12},{64,64,18},steel);
                plank.box({0,0,-2},{64,66,4},leaf);
                plank.box({0,-33,-10},{44,2,3},mint);
            }
            Planks.Add(Model(plank));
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
    for(auto s:c.spikes)
    {
        double base=s.z-16;
        Static.box({s.x,0,base+1},{46,60,4},carbon);
        for(int i=-1;i<=1;++i) for(int j=-1;j<=1;++j)
            Static.tube({s.x+15*i,18.*j,base+2},{s.x+15*i,18.*j,base+32},7,.2,ivory);
    }
    Model(Static);
    auto* rock=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_cliff_side.M_cliff_side"));
    for(auto t:c.tunnels)
    {
        if(t.z!=0)
        {
            Mesh wall;
            double low=t.z-(t.right-t.left)-32;
            for(double x=t.left;x<t.right;x+=8)
            {
                double end=x+8;
                Vec a{x,-76,c.roof(t,x)-6},b{end,-76,c.roof(t,end)-6};
                Vec foot{x,-76,low},next{end,-76,low};
                Vec back{0,145,0};
                wall.quad(foot,next,b,a,bark);
                wall.quad(a,b,b+back,a+back,leaf);
                if(x==t.left) wall.quad(foot,a,a+back,foot+back,bark);
                if(end==t.right) wall.quad(next,next+back,b+back,b,bark);
            }
            Model(wall,false,rock);
        }
        Model(passage(c,t));
    }
    Mesh box;
    box.box({},{30,25,30},steel);
    box.box({0,-13,0},{25,3,23},glass);
    box.rim({0,-16,0},7,2,gold,16);
    for(auto p:c.boxes)
    {
        auto* prop=Model(box);
        prop->SetRelativeLocation(HillPos(p.x,p.z,c.palmBox(p.x)? -7:0));
        Props.Add(prop);
    }
    Mesh pellet;
    pellet.oval({},{6,6,6},red);
    for(int j=0;j<24;++j) Bullets.Add(Model(pellet));
    Boss.Add(Model(airship()));
    Mesh ball,chain;
    ball.oval({},{20,20,20},steel,24,16);
    ball.rim({0,-14,0},14,2,copper);
    chain.rim({},4,1.8,steel,12,6);
    Boss.Add(Model(ball));
    for(int j=1;j<10;++j) Boss.Add(Model(chain));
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
    Lantern->SetRelativeLocation(Feet+HillPos(Run.chuteIndex>=0 ? 13 : 23*Run.facing,Run.chuteIndex>=0 ? 26 : 42,Run.chuteIndex>=0 ? 31 : 32));
    LampCore->SetRelativeLocation(Lantern->GetRelativeLocation());
    int k=0;
    for(size_t i=0;i<c.decks.size();++i)
    {
        auto d=c.decks[i];
        if(!d.type) continue;
        int count=d.type==1 ? int((d.right-d.left)/16) : 1;
        for(int j=0;j<count;++j)
        {
            double at=d.left+(d.right-d.left)*(j+.5)/count;
            Planks[k++]->SetRelativeLocation(HillPos(at+d.shift(Run.ticks),Run.deckTop(i,at)));
        }
    }
    for(int i=0;i<Props.Num();++i) Props[i]->SetVisibility(!Run.opened[i]);
    for(int i=0;i<Bullets.Num();++i)
    {
        bool active=i<int(Run.shots.size());
        Bullets[i]->SetVisibility(active);
        if(active) Bullets[i]->SetRelativeLocation(HillPos(Run.shots[i].p.x,Run.shots[i].p.z));
    }
    auto a=Run.craft(),b=Run.wreckingBall();
    for(int i=0;i<Boss.Num();++i)
    {
        Boss[i]->SetVisibility(Run.health>0 && (i || !Run.hitDelay || Run.hitDelay%6<4));
        double t=i<2?double(i):(i-1)*.1;
        Boss[i]->SetRelativeLocation(HillPos(a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t));
    }
}
