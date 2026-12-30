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
    if(Run.map.meadow()){
        if(auto* material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_SpringMeadow.M_SpringMeadow"))){
            MeadowSky=UMaterialInstanceDynamic::Create(material,this);
            Mesh vista;
            vista.mapped=true;
            vista.quad({-4000,0,-2000},{4000,0,-2000},{4000,0,2000},{-4000,0,2000},chalk);
            // The camera is pitched down eight degrees. Hold the horizon
            // slightly above center, independent of lane height and FOV.
            for(auto& vertex:vista.vertices){
                vertex.u=vertex.p.x*.25;
                vertex.v=vertex.p.z*.25+76;
            }
            MeadowBackdrop=Model(vista,false,MeadowSky);
            MeadowBackdrop->SetCastShadow(false);
            MeadowBackdrop->SetVisibleInRayTracing(false);
            Mist->SetFogDensity(.008f);
            Mist->SetSecondFogDensity(0);
            Mist->SetStartDistance(8000);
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
        MeadowBackdrop->SetRelativeLocation(View-FVector(0,7360,0));
        MeadowSky->SetScalarParameterValue(TEXT("Clock"),float(Time));
        MeadowSky->SetScalarParameterValue(TEXT("MoveX"),float(View.X/4.));
        MeadowSky->SetScalarParameterValue(TEXT("MoveZ"),float(View.Z/4.-76.));
    }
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
