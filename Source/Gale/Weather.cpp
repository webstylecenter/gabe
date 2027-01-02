#include "GaleMode.h"
#include "Studio.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
// Depth is measured from the normal gameplay camera. Keep the land fixed
// along the course so perspective, including occlusion, drives parallax.
Gale::Art::Mesh BuildBay(double length)
{
    using namespace Gale::Art;
    Mesh mesh;
    mesh.mapped=true;
    auto strip=[&](double margin,double step,int rows,auto sample){
        int columns=int(std::ceil((length+2*margin)/step))+1;
        for(int j=0;j<rows;++j){
            for(int i=0;i<columns;++i){
                double x=i*step-margin;
                auto [depth,height,band]=sample(x,j);
                int v=mesh.vertex({x,depth-460,height},up,{0xffffff,.68,0,band});
                mesh.vertices.back().u=x;
                mesh.vertices.back().v=depth;
                if(i && j){
                    mesh.tri(v-columns-1,v-columns,v);
                    mesh.tri(v-columns-1,v,v-1);
                }
            }
        }
    };
    // UV1 stores signed distance to the beach. The sea stays level even
    // where the coastline curves away from the viewer.
    strip(4800,24,57,[](double x,int j){
        double shore=2050+290*std::sin(x*.0031)+116*std::sin(x*.0076+.6)+52*std::sin(x*.014);
        double depth=j<=48 ? 650+(shore-650)*j/48. : shore+(3200-shore)*(j-48)/8.;
        double inland=shore-depth;
        double dune=FMath::SmoothStep(295.,710.,inland);
        double roll=std::sin(.009*x+.004*depth)*14+std::sin(.017*x-.011*depth)*7
                    +22*FMath::PerlinNoise2D(FVector2D(x/154.,depth/122.));
        double height=-250+12*FMath::SmoothStep(0.,240.,inland)+dune*(18+roll*.81)
                      -119*(1.-FMath::SmoothStep(650.,1050.,depth));
        return Vec{depth,height,inland};
    });
    // One continuous seabed. The signed elevation survives in UV1 even
    // where submerged vertices have been flattened to the water surface.
    strip(7680,24,226,[](double x,int j){
        double depth=3200+j*24.;
        auto noise=[&](double scale){return double(FMath::PerlinNoise2D(FVector2D(x/scale+12.7,depth/scale)));};
        double foothills=std::exp(-FMath::Square((depth-4070+160*noise(450))/490.));
        double spine=std::exp(-FMath::Square((depth-6840+440*std::sin(x*.002))/980.));
        double erosion=std::abs(noise(690)+.41*noise(291)+.15*noise(114)+.065*noise(48));
        double summit=503+332*noise(1450)+121*std::sin(x*.0038);
        double height=-145+foothills*(113+134*std::sin(x*.0025)+116*noise(344)+46*noise(114))
                      +spine*(169+summit*std::max(.08,1.-.77*erosion)+62*noise(120)+18*noise(48))
                      +135*std::exp(-FMath::Square((depth-5480)/665.))*(1.+noise(375));
        return Vec{depth,std::max(0.,height)-250.,4096.+height};
    });
    // Average adjacent face normals to soften the ridges without losing
    // the silhouette. Store the terrain-space normal in linear vertex RGB.
    for(auto& v:mesh.vertices) v.n={0,0,0};
    for(size_t i=0;i<mesh.indices.size();i+=3){
        auto& a=mesh.vertices[mesh.indices[i]];
        auto& b=mesh.vertices[mesh.indices[i+1]];
        auto& c=mesh.vertices[mesh.indices[i+2]];
        Vec n=(b.p-a.p).cross(c.p-a.p).unit();
        a.n=a.n+n;
        b.n=b.n+n;
        c.n=c.n+n;
    }
    for(auto& v:mesh.vertices){
        v.n=v.n.unit();
        auto encode=[](double n){return uint32_t(127.5+127.5*n);};
        v.paint.rgb=(encode(v.n.x)<<16)|(encode(v.n.y)<<8)|encode(v.n.z);
    }
    return mesh;
}

// Sample the rendered triangles directly so roots stay on the dunes.
// Separate patches allow Unreal to cull flowers outside the camera.
template<class Emit>
void PlantBay(const Gale::Art::Mesh& ground,double length,Emit emit)
{
    using namespace Gale::Art;
    FRandomStream random(71633);
    auto rnd=[&](){return double(random.FRand());};
    std::vector<Mesh> patches(int(length/600)+6);
    constexpr Paint stem{0x336412,.7,0,8192},blade{0x77ad17,.7,0,8192};
    for(size_t i=0;i<ground.indices.size();i+=3){
        auto& a=ground.vertices[ground.indices[i]];
        if(a.paint.glow>3000) break;
        if(a.paint.glow<270 || a.u< -1500 || a.u>length+1500) continue;
        auto& m=patches[int((a.u+1500)/600)];
        Vec u=ground.vertices[ground.indices[i+1]].p-a.p;
        Vec v=ground.vertices[ground.indices[i+2]].p-a.p;
        double area=std::abs(u.cross(v).z)*.5;
        int count=int(area/174.+rnd());
        for(int k=0;k<count;++k){
            double r=rnd(),t=rnd();
            if(r+t>1){r=1-r;t=1-t;}
            Vec root=a.p+u*r+v*t;
            if(a.paint.glow-u.y*r-v.y*t<337 || root.y<345) continue;
            double patch=FMath::PerlinNoise2D(FVector2D(root.x/86.,root.y/74.));
            double h=4.+rnd()*7.;
            Vec tip=root+Vec{rnd()*4-2,rnd()*2-1,h};
            auto leafAt=[&](Vec end,Paint paint){
                int n=m.vertex(root-right*.64-up*.6,front,paint);
                m.vertex(root+right*.64-up*.6,front,paint);
                m.vertex(end,front,paint);
                m.tri(n,n+1,n+2);
            };
            leafAt(root+Vec{rnd()*10-5,1,h*.68},blade);
            if(rnd()>.52+patch*.85) continue;
            leafAt(tip+up,stem);
            double pick=rnd(),size=1.1+rnd()*1.45;
            Paint petal{pick<.39?0xfffdeaU:pick<.86?0xffc709U:pick<.94?0xff6319U:0xbc73ffU,.7,0,8192};
            int center=m.vertex(tip+front*.54,front,{0xff8605,.7,0,8192});
            double phase=rnd()*6.28;
            for(int j=0;j<8;++j){
                double angle=phase+j*.7853981634;
                Vec edge=right*std::cos(angle)+up*(.83*std::sin(angle));
                m.vertex(tip+edge*(size*(j%2?.61:1.)),front,petal);
                m.tri(center,center+1+j,center+1+(j+1)%8);
            }
        }
    }
    for(auto& patch:patches) if(!patch.vertices.empty()) emit(patch);
}
}

void AGaleMode::ConfigureWeather()
{
    using namespace Gale::Art;
    struct Lighting
    {
        FRotator Rotation;
        FLinearColor Sunlight,Haze;
        float Lux,Sky,Density,Bias;
    };
    static const Lighting Presets[]={
        {{-48,-37,0},{1,.91f,.74f},{.29f,.56f,.71f},15,1,.072f,-.34f},
        {{-11,-64,0},{.35f,.48f,.78f},{.033f,.066f,.125f},1.6f,.55f,.19f,-.89f},
        {{-18,-26,0},{1,.54f,.22f},{.86f,.36f,.15f},12,.85f,.097f,-.14f},
        {{-23,-131,0},{.85f,.9f,1},{.55f,.71f,.91f},8,.94f,.132f,.2f}
    };
    auto& Look=Presets[Climate];
    Sun->SetWorldRotation(Look.Rotation);
    Sun->SetLightColor(Look.Sunlight);
    Sun->SetIntensity(Look.Lux);
    Sun->SetLightSourceAngle(Climate==1 ? 7.f : 1.65f);
    Fill->SetIntensity(Look.Sky);
    Mist->SetFogDensity(Look.Density);
    Mist->SetFogInscatteringColor(Look.Haze);
    Mist->SetSecondFogDensity(Climate==1 ? .17f : .067f);
    Mist->SetStartDistance(Climate==1 ? 2350.f : 3550.f);
    auto& Grade=Camera->GetCameraComponent()->PostProcessSettings;
    Grade.AutoExposureBias=Look.Bias;
    Grade.ColorSaturation=FVector4(1.,1.,1.,Climate==1 ? .74 : Climate==3 ? .85 : 1.04);
    Grade.BloomIntensity=Climate==1 ? .51f : .24f;
    if(Tide) Tide->SetScalarParameterValue(TEXT("Season"),Climate);
    Squall=nullptr;
    Clouds=nullptr;
    Bolt=nullptr;
    MeadowSky=nullptr;
    MeadowBackdrop=nullptr;
    MeadowLand=nullptr;
    Mist->SetVolumetricFog(Run.map.mine());
    if(Run.map.mine()){
        // Start scattering beyond the lane (camera depth 460, 4 cm/unit).
        Mist->SetVolumetricFogStartDistance(2240.f);
        Mist->SetVolumetricFogNearFadeInDistance(420.f);
        Mist->SetVolumetricFogDistance(6300.f);
        Mist->SetVolumetricFogScatteringDistribution(.18f);
        Mist->SetVolumetricFogExtinctionScale(.8f);
        Mist->SetVolumetricFogEmissive(FLinearColor(.004f,.012f,.02f));
        Sun->SetIntensity(2.4f);
        Sun->SetLightColor(FLinearColor(.53f,.73f,.9f));
        Fill->SetIntensity(.62f);
        Mist->SetFogDensity(.14f);
        Mist->SetStartDistance(2400);
        Mist->SetFogInscatteringColor(FLinearColor(.038f,.094f,.12f));
        Grade.AutoExposureBias=-.38f;
        Grade.BloomIntensity=.42f;
        return;
    }
    if(Run.map.meadow()){
        if(auto* material=LoadObject<UMaterialInterface>(nullptr,Run.map.marble()?TEXT("/Game/CoastArt/M_Marble.M_Marble"):TEXT("/Game/CoastArt/M_SpringMeadow.M_SpringMeadow"))){
            MeadowSky=UMaterialInstanceDynamic::Create(material,this);
            Mesh vista;
            vista.mapped=true;
            vista.quad({-32000,0,-16000},{32000,0,-16000},{32000,0,16000},{-32000,0,16000},chalk);
            // The camera is pitched down eight degrees. Hold the horizon
            // slightly above center, independent of lane height and FOV.
            for(auto& vertex:vista.vertices){
                vertex.u=vertex.p.x*(460./14000.);
                vertex.v=vertex.p.z*(460./14000.)+76;
            }
            MeadowBackdrop=Model(vista,false,MeadowSky);
            MeadowBackdrop->SetCastShadow(false);
            MeadowBackdrop->SetVisibleInRayTracing(false);
            Mist->SetFogDensity(.008f);
            Mist->SetSecondFogDensity(0);
            Mist->SetStartDistance(70000);
            if(!Run.map.marble()){
            auto bay=BuildBay(Run.map.finish);
            MeadowLand=Model(bay,false,MeadowSky);
            PlantBay(bay,Run.map.finish,[&](const Mesh& patch){
                auto* flowers=Model(patch,false,MeadowSky);
                flowers->SetCastShadow(false);
                flowers->SetVisibleInRayTracing(false);
                flowers->AttachToComponent(MeadowLand,FAttachmentTransformRules::KeepRelativeTransform);
            });
            MeadowLand->SetCastShadow(false);
            MeadowLand->SetVisibleInRayTracing(false);
            }
            Sun->SetLightColor(FLinearColor(1,.955f,.84f));
            Fill->SetIntensity(1.16f);
        }
    }
    if(Climate==0) return;
    if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_Squall.M_Squall")))
    {
        Squall=UMaterialInstanceDynamic::Create(Material,this);
        Squall->SetScalarParameterValue(TEXT("Season"),Climate);
        Garden Field(990,Climate);
        Field.precipitation();
        auto* Sheet=Model(Field.m,false,Squall);
        Sheet->SetCastShadow(false);
        Sheet->SetVisibleInRayTracing(false);
        // Vertex animation wraps the volume around the player for the entire course.
        Sheet->SetBoundsScale(24.f);
        Sheet->SetTranslucentSortPriority(5);
    }
    if(Climate!=1) return;
    if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_Cloudbank.M_Cloudbank")))
    {
        Clouds=UMaterialInstanceDynamic::Create(Material,this);
        Mesh Sky;
        Sky.mapped=true;
        double End=Run.map.finish+12000.;
        Sky.quad({-12000,7900,-1100},{End,7900,-1100},{End,7900,6200},{-12000,7900,6200},chalk);
        Sky.vertices[1].u=Sky.vertices[2].u=1.;
        Sky.vertices[2].v=Sky.vertices[3].v=1.;
        Model(Sky,false,Clouds)->SetCastShadow(false);
    }
    if(auto* Sparks=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_Sparks.M_Sparks")))
    {
        auto* Arc=UMaterialInstanceDynamic::Create(Sparks,this);
        Arc->SetVectorParameterValue(TEXT("Tint"),FLinearColor(12,21,38));
        Garden Strike(782);
        Strike.lightning();
        Bolt=Model(Strike.m,false,Arc);
        Bolt->SetCastShadow(false);
        Bolt->SetVisibility(false);
    }
}

void AGaleMode::UpdateWeather(double Time,const FVector& View)
{
    for(auto* Material : {Tide.Get(),PalmBark.Get(),PalmLeaves.Get()})
        if(Material) Material->SetScalarParameterValue(TEXT("Clock"),float(Time));
    if(Tide) Tide->SetScalarParameterValue(TEXT("Seconds"),float(Time)); // Legacy M_Tide
    if(MeadowSky && MeadowBackdrop){
        MeadowBackdrop->SetRelativeLocation(View-FVector(0,56000,0));
        MeadowSky->SetScalarParameterValue(TEXT("Clock"),float(Time));
        MeadowSky->SetScalarParameterValue(TEXT("MoveX"),float(View.X/4.));
        double rise=std::clamp((View.Z/4.-76.)*.15,-32.,42.);
        if(MeadowLand)MeadowLand->SetRelativeLocation(FVector(0,0,View.Z-4*rise));
    }
    if(Run.map.mine())return;
    if(Run.map.forest())
    {
        float Burn=Run.map.environment ? (Run.map.environment==2?1.f:0.f) : float(std::clamp(Run.raidEnd<0?0.:Run.raidEnd==0?1.:(Run.ticks-Run.raidEnd)/60.,0.,1.));
        Sun->SetLightColor(FMath::Lerp(FLinearColor(1,.97f,.78f),FLinearColor(1,.36f,.11f),Burn));
        Sun->SetIntensity(13-5*Burn);
        Mist->SetFogDensity(.16f+.065f*Burn);
        Mist->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.18f,.43f,.34f),FLinearColor(.53f,.13f,.043f),Burn));
        Mist->SetStartDistance(2100);
        double Distance=std::abs(Run.x-Run.map.bridgeX);
        float Spray=float(std::clamp((800-Distance)/440.,0.,1.));
        if(Run.map.jungle && Spray>0)
        {
            Sun->SetLightColor(FMath::Lerp(FLinearColor(1,.36f,.11f),FLinearColor(.58f,.92f,1),Spray));
            Mist->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.53f,.13f,.043f),FLinearColor(.12f,.41f,.59f),Spray));
            Mist->SetStartDistance(2100-440*Spray);
        }
    }
    if(Climate==0) return;
    float Flash=0;
    if(Climate==1)
    {
        // One isolated pulse per strike. The rear sky and sunlight fade together.
        double Cycle=std::fmod(Time+6.,17.);
        bool Second=Cycle>=8.;
        double Age=Cycle-(Second ? 8. : 0.);
        if(Flashes && Age<.82) Flash=float(std::exp(-4.4*Age));
        if(Bolt)
        {
            Bolt->SetVisibility(Flash>.29f);
            if(Flash>.29f)
            {
                double Side=Second ? 1. : -1.;
                Bolt->SetRelativeLocation(FVector(View.X+Side*1950.,-3800.,View.Z-630.));
                Bolt->SetRelativeScale3D(FVector(Side,1.,1.));
            }
        }
        Sun->SetIntensity(1.6f+Flash*14.f);
        if(Clouds)
        {
            Clouds->SetScalarParameterValue(TEXT("Clock"),float(Time));
            Clouds->SetScalarParameterValue(TEXT("Flash"),Flash);
        }
    }
    if(Squall)
    {
        Squall->SetScalarParameterValue(TEXT("MoveX"),float(View.X/4.));
        Squall->SetScalarParameterValue(TEXT("MoveZ"),float(View.Z/4.-115.));
        Squall->SetScalarParameterValue(TEXT("Clock"),float(Time));
        Squall->SetScalarParameterValue(TEXT("Flash"),Flash);
    }
}
