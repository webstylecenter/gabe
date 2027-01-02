#include "GaleMode.h"
#include "RenderingThread.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "Hill.h"
#include "Atelier.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Modules/ModuleManager.h"
#include "InputCoreTypes.h"
#include "ProceduralMeshComponent.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Gale, "Gale");

// The meadow scrolls several layers inside one camera-relative material.
// Its mesh velocity cannot reproject those layers. Let UE fall back to FXAA
// for this world's gameplay views without changing editor or project settings.
class FMeadowViewExtension final : public FWorldSceneViewExtension
{
public:
    FMeadowViewExtension(const FAutoRegister& Register,UWorld* World)
        : FWorldSceneViewExtension(Register,World) {}

    void SetupViewFamily(FSceneViewFamily& Family) override
    {
        if(Family.EngineShowFlags.Game) Family.EngineShowFlags.SetTemporalAA(false);
    }
};

namespace
{
using V=FVector;
using R=FRotator;
namespace Art=Gale::Art;
constexpr double Unit=4;
V At(double X,double Z,double Depth=0) { return V(X,Depth,Z)*Unit; }
V FromArt(Art::Vec A) { return V(A.x,-A.y,A.z); }
constexpr int32 Capacity=128;
template<size_t Count>
bool LoadStatue(const TCHAR* file,Art::Mesh (&parts)[Count])
{
    TArray<uint8> data;
    if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/file))) return false;
    FMemoryReader reader(data);
    for(auto& m:parts)
    {
        uint32 count=0;
        reader<<count;
        if(!count || count%3 || count>100000 || reader.TotalSize()-reader.Tell()<28*int64(count)) return false;
        for(uint32 i=0;i<count;++i)
        {
            float x,y,z,nx,ny,nz;
            uint32 color;
            reader<<x<<y<<z<<nx<<ny<<nz<<color;
            m.vertex({x,y,z},{nx,ny,nz},Art::Paint{color,.31,.16});
            if(i%3==2) m.tri(i-2,i-1,i);
        }
    }
    return !reader.IsError();
}
}

UProceduralMeshComponent* AGaleMode::BuildShip()
{
    Art::Mesh pilot[1];
    if(LoadStatue(TEXT("Courses/Pilot.bin"),pilot))
        return Model(Art::airship(std::move(pilot[0])));
    return Model(Art::airship());
}

AGaleMode::AGaleMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    DefaultPawnClass=nullptr;
    HUDClass=AGaleHUD::StaticClass();
}

UProceduralMeshComponent* AGaleMode::Model(const Art::Mesh& Geometry,bool Water,UMaterialInterface* Terrain,bool Horizontal)
{
    auto* Part=NewObject<UProceduralMeshComponent>(Stage.Get());
    Part->SetupAttachment(Stage->GetRootComponent());
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    FProcMeshSection Section;
    Section.bEnableCollision=false;
    Section.ProcVertexBuffer.Reserve(int32(Geometry.vertices.size()));
    for(auto& Source:Geometry.vertices)
    {
        FProcMeshVertex Vertex;
        Vertex.UV3=FVector2D(Source.p.z/52.,0.);
        Vertex.Position=FromArt(Source.p)*Unit;
        Vertex.Normal=FromArt(Source.n);
        if(Vertex.Normal.IsNearlyZero()) Vertex.Normal=V::UpVector;
        V Tangent=V::CrossProduct(FMath::Abs(Vertex.Normal.Z)>.97 ? V::RightVector : V::UpVector,Vertex.Normal);
        Vertex.Tangent=FProcMeshTangent(Tangent.GetSafeNormal(),false);
        auto C=Source.paint;
        Vertex.Color=FColor(uint8(C.rgb>>16),uint8(C.rgb>>8),uint8(C.rgb),255);
        Vertex.UV0=FVector2D(C.rough,C.metal);
        if(Geometry.mapped)
        {
            Vertex.UV0=FVector2D(Source.u,Source.v);
            Vertex.Tangent=FProcMeshTangent((-Tangent).GetSafeNormal(),true);
        }
        else if(Terrain)
        {
            // Project steep banks across their depth to avoid smearing
            // the entire side of a pit with one texel of grass.
            if((Horizontal && std::abs(Vertex.Normal.Z)<.4) || (!Horizontal && std::abs(Vertex.Normal.X)>.89))
            {
                Vertex.UV0=FVector2D(Source.p.y/88.,-Source.p.z/88.);
                Vertex.Tangent=FProcMeshTangent(V::RightVector,false);
            }
            else
            {
            Vertex.UV0=Horizontal ? FVector2D(Source.p.x/88.,-Source.p.y/88.)
                                  : FVector2D(Source.p.x/325.-std::floor(Geometry.vertices.front().p.x/325.),-Source.p.z/325.);
            Vertex.Tangent=FProcMeshTangent((V::ForwardVector-Vertex.Normal*Vertex.Normal.X).GetSafeNormal(),false);
            }
        }
        bool Curtain=Water && C.rough>.15;
        Vertex.UV1=FVector2D(C.glow,Curtain ? 1. : 0.);
        Vertex.UV2=FVector2D(Source.p.x/52.,(Curtain ? Source.p.z : Source.p.y)/52.);
        if(Water) Vertex.UV3=FVector2D(Source.u,Source.v);
        if(!Geometry.wind.empty())
        {
            auto W=Geometry.wind[Section.ProcVertexBuffer.Num()];
            Vertex.UV1=FVector2D(W.x,W.y);
            Vertex.UV3=FVector2D(W.z,0.);
        }
        if(Terrain && Terrain==Squall.Get())
        {
            Vertex.UV1=FVector2D(C.glow,C.metal);
            // Wrap the centre once per drop. An independently wrapped corner
            // would draw a triangle across the entire precipitation volume.
            auto Center=Geometry.vertices[Section.ProcVertexBuffer.Num() & ~3].p;
            Vertex.UV2=FVector2D(Center.x,Center.y);
            Vertex.UV3=FVector2D(Center.z,0.);
        }
        Section.SectionLocalBox+=Vertex.Position;
        Section.ProcVertexBuffer.Add(Vertex);
    }
    Section.ProcIndexBuffer.Reserve(int32(Geometry.indices.size()));
    for(int I:Geometry.indices) Section.ProcIndexBuffer.Add(uint32(I));
    Part->SetMaterial(0,Terrain ? Terrain : (Water && Tide ? static_cast<UMaterialInterface*>(Tide.Get()) : Surface.Get()));
    Part->SetProcMeshSection(0,Section);
    Part->RegisterComponent();
    return Part;
}

void AGaleMode::BeginPlay()
{
    Super::BeginPlay();
    SetActorHiddenInGame(false);
    Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_CoastStone.M_CoastStone"));
    if(!Surface) Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_Solar.M_Solar"));
    auto* Water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_Breakers.M_Breakers"));
    if(!Water) Water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_Tide.M_Tide"));
    if(Water) Tide=UMaterialInstanceDynamic::Create(Water,this);
    auto* Sky=NewObject<USkyAtmosphereComponent>(this);
    Sky->RegisterComponent();
    Sun=NewObject<UDirectionalLightComponent>(this);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetWorldRotation(R(-32,-36,0));
    Sun->SetLightSourceAngle(1.65f);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetIntensity(12.f);
    Sun->SetLightColor(FLinearColor(1,.85f,.68f));
    Sun->RegisterComponent();
    Fill=NewObject<USkyLightComponent>(this);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetRealTimeCapture(true);
    Fill->RegisterComponent();
    Mist=NewObject<UExponentialHeightFogComponent>(this);
    Mist->SetFogDensity(.086f);
    Mist->SetFogInscatteringColor(FLinearColor(.29f,.56f,.71f));
    Mist->SetFogMaxOpacity(.68f);
    Mist->SetSecondFogDensity(.067f);
    Mist->SetSecondFogHeightOffset(-1590.f);
    Mist->SetSecondFogHeightFalloff(.85f);
    Mist->SetFogHeightFalloff(.095f);
    Mist->SetStartDistance(3550.f);
    Mist->RegisterComponent();
    Camera=GetWorld()->SpawnActor<ACameraActor>();
    Camera->GetCameraComponent()->SetFieldOfView(67);
    auto& Grade=Camera->GetCameraComponent()->PostProcessSettings;
    Grade.bOverride_AutoExposureBias=true;
    Grade.AutoExposureBias=-.35f;
    Grade.bOverride_BloomIntensity=true;
    Grade.BloomIntensity=.24f;
    Grade.bOverride_ColorSaturation=true;
    Grade.ColorSaturation=FVector4(1.,1.,1.,1.04);
    if(auto* PC=GetWorld()->GetFirstPlayerController())
    {
        AddTickPrerequisiteActor(PC);
        PC->bAutoManageActiveCameraTarget=false;
        PC->SetViewTarget(Camera);
        PC->SetInputMode(FInputModeGameOnly());
    }
    int32 StartSlot=ReadSeries()?7:5;
#if WITH_EDITOR
    FParse::Value(FCommandLine::Get(),TEXT("GaleLevel="),StartSlot);
#endif
    Flashes=!FParse::Param(FCommandLine::Get(),TEXT("NoLightning"));
    if(StartSlot==7) LoadTrack(6,Series.next(false,0));
    else LoadTrack(StartSlot==6 ? 6 : StartSlot==5 ? 5 : FMath::Clamp(StartSlot,1,4)-1);
    if(!Surface || !Tide) Notice(TEXT("Missing materials. Check Output Log > LogPython."));
}

void AGaleMode::Notice(const FString& Text)
{
    Message=Text;
    MessageUntil=GetWorld()->GetTimeSeconds()+4;
}

bool AGaleMode::ReadSeries()
{
    FString data;
    return FFileHelper::LoadFileToString(data,*(FPaths::ProjectSavedDir()/TEXT("Courses/Series.txt"))) &&
        Series.read(TCHAR_TO_UTF8(*data));
}

void AGaleMode::LoadTrack(int32 Slot,int32 Level)
{
    Gale::Course Course;
    FString ResultsPath;
    FString TrackChoice;
    if(Slot==6)
    {
        FString Layout;
        auto Path=FPaths::ProjectSavedDir()/TEXT("Courses/Atelier.track");
        if(Level<0 && ReadSeries())Level=Series.index(Series.selected);
        if(Level>=0 && Level<int32(Series.levels.size())){
            const auto& file=Series.levels[Level].file;
            Path=FPaths::ProjectSavedDir()/TEXT("Courses/Levels")/(FString(UTF8_TO_TCHAR(file.c_str()))+TEXT(".track"));
        }
#if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("GaleStudioPreview")))
            Path=FPaths::ProjectIntermediateDir()/TEXT("Checks/Layers.track");
#endif
        if(!FFileHelper::LoadFileToString(Layout,*Path) || !Gale::atelier(TCHAR_TO_UTF8(*Layout),Course))
        {
            if(!Stage) LoadTrack(0);
            Notice(TEXT("Studio: publish a valid layout first"));
            return;
        }
        int32 Marker=Layout.Find(TEXT("\nmusic "));
        if(Marker>=0){
            TrackChoice=Layout.Mid(Marker+7).TrimEnd();
            Layout.LeftInline(Marker+1);
        }
        ResultsPath=FPaths::ProjectSavedDir()/FString::Printf(TEXT("CourseBest-%08X.txt"),FCrc::StrCrc32(*Layout));
    }
    else if(Slot==1) Course=Gale::jungleCourse();
    else if(Slot==5)
    {
        Course=Gale::hillside();
        if(Course.profile.empty()) { LoadTrack(0); return; }
    }
    else
    {
    const TCHAR* Files[]={TEXT("Sunbreak.gale"),TEXT("Reef.gale"),TEXT("Amberwood.gale"),TEXT("Frostline.gale"),TEXT("Custom.gale")};
    const FString Location=Slot==4 ? FPaths::ProjectSavedDir() : FPaths::ProjectContentDir();
    const FString Path=FPaths::Combine(Location,TEXT("Courses"),Files[Slot]);
    FString Data;
    if(!FFileHelper::LoadFileToString(Data,*Path))
    {
        Notice(FString::Printf(TEXT("Missing %s/Courses/%s"),Slot==4 ? TEXT("Saved") : TEXT("Content"),Files[Slot]));
        return;
    }
    std::string Error=Gale::Course::read(TCHAR_TO_UTF8(*Data),Course);
    if(!Error.empty())
    {
        Notice(UTF8_TO_TCHAR(Error.c_str()));
        return;
    }
    }
    Series.current=Level>=0 && Level<int32(Series.levels.size())?Series.levels[Level].id:std::string();
    if(Level>=0)UE_LOG(LogTemp,Display,TEXT("Studio level %d: %s"),Level+1,UTF8_TO_TCHAR(Series.current.c_str()));
    MusicChoice=TrackChoice;
    Active=Slot;
    Climate=Course.jungle || Slot>=4 ? 0 : Slot;
    if(Stage){
        // Finish queued mesh updates before retiring the previous scene proxies.
        FlushRenderingCommands();
        Stage->Destroy();
        FlushRenderingCommands();
        FinishBoard=nullptr;
        FinishSmile=nullptr;
        StudioPole=nullptr;
    }
    Stage=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Stage.Get());
    Stage->SetRootComponent(Root);
    Root->RegisterComponent();
    Fans.Reset();
    Guards.Reset();
    GuardParts.Reset();
    Reeds.Reset();
    RingPool.Reset();
    Particles.Reset();
    if(Course.goalMode>=2 && !BoardFont)
        BoardFont=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    RecordPath=ResultsPath;
    Run.start(std::move(Course));
    MeadowView.Reset();
    bool UseSpatialAA=Run.map.meadow();
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("GaleCapture")) &&
       FParse::Param(FCommandLine::Get(),TEXT("GaleTemporalTest"))) UseSpatialAA=false;
#endif
    if(UseSpatialAA) MeadowView=FSceneViewExtensions::NewExtension<FMeadowViewExtension>(GetWorld());
#if WITH_EDITOR
    // Reproducible camera checks in UnrealEditor -game, in course units.
    int32 ReviewX=0;
    if(!Ready && FParse::Value(FCommandLine::Get(),TEXT("GaleView="),ReviewX))
    {
        Run.x=std::clamp(double(ReviewX),0.,double(Run.map.finish));
        Run.z=Run.map.ground(Run.x);
        if(Run.map.jungle)
        {
            Run.miniCleared=Run.x>=Run.map.second;
            if(Run.x>Run.map.beacon+180) Run.raidEnd=0;
            Run.chase=int(std::clamp((Run.x-Run.map.runway())/5.73,0.,1800.));
            for(size_t I=0;I<Run.map.passages.size();++I)
            {
                auto& Path=Run.map.passages[I];
                if(Run.x<Path.line.front().x || Run.x>=Path.line.back().x) continue;
                Run.passageIndex=int(I);
                for(size_t J=0;J<Path.line.size();++J)
                    if(Path.line[J].x>=Run.x) {Run.travelled=Path.distance[J];break;}
                Run.vx=9;Run.rolling=true;Run.ridePassage();
            }
        }
        int32 ReviewSteps=0;
        int32 ReviewAct=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("GaleReplay="),ReviewAct) && ReviewAct>=1 && ReviewAct<=5)
        {
            FString commands;
            FString path=FPaths::ProjectDir()/(ReviewAct==5 ? FString(TEXT("LocalFan/full.txt")) : ReviewAct==4 ? FString(TEXT("LocalFan/fight.txt")) : FString::Printf(TEXT("LocalFan/route%d.txt"),ReviewAct));
            if(FFileHelper::LoadFileToString(commands,*path))
            {
                ReviewSteps=commands.Len()*8;
                FParse::Value(FCommandLine::Get(),TEXT("GaleSteps="),ReviewSteps);
                for(int32 j=0;j<FMath::Clamp(ReviewSteps,0,FMath::Min(12000,commands.Len()*8));++j)
                {
                    int action=commands[j/8]-'0';
                    if(action<0 || action>7) break;
                    Run.replayCommand(action,j%8);
                }
                UE_LOG(LogTemp,Display,TEXT("Gale replay %d tick %d position %.1f %.1f lives %d"),ReviewAct,Run.ticks,Run.x,Run.z,Run.lives);
            }
        }
        else if(FParse::Value(FCommandLine::Get(),TEXT("GaleSteps="),ReviewSteps))
        {
            Run.vx=6;
            // Review the Act 2 bank from its upper approach with no jump.
            int32 RollSpeed=0;
            bool roll=FParse::Value(FCommandLine::Get(),TEXT("GaleRoll="),RollSpeed);
            if(roll)
            {
                Run.vx=FMath::Clamp(RollSpeed,1,16);
                for(const auto& deck:Run.map.decks)
                    if((deck.terrain() || deck.type==1) && deck.left<=Run.x && Run.x<deck.right)
                        Run.z=FMath::Max(Run.z,deck.height(Run.x,0,0));
            }
            for(int32 j=0;j<FMath::Clamp(ReviewSteps,0,1800);++j) Run.step({1,roll});
        }
#if WITH_EDITOR
        int32 Power=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("GalePower="),Power)){
            Run.invincible=Power==5?1200:0;
            Run.barrier=Power==4 || Power>=7;
            Run.element=Power>=7?Power:0;
            Run.shoes=Power==3?1200:0;
            Run.pickupTicks=Power==6?54:0;
        }
#endif
        int32 ReviewHeight=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("GaleHeight="),ReviewHeight))
        {
            Run.z=ReviewHeight;
            Run.grounded=false;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("GaleChute")))
            for(size_t i=0;i<Run.map.tunnels.size();++i)
            {
                auto t=Run.map.tunnels[i];
                if(t.z!=0 && Run.x>=t.left && Run.x<t.right)
                {
                    Run.chuteIndex=int(i);
                    Run.chuteU=(Run.x-t.left)/256.;
                    auto point=Gale::Course::chute(t.left,t.z,Run.chuteU);
                    Run.x=point.x; Run.z=point.z-17; Run.rolling=true;
                    break;
                }
            }
    }
#endif
    ConfigureWeather();
    BuildCoast();
    Ready=true;
    Message.Reset();
    ResetView();
}

void AGaleMode::ResetView()
{
    FinishSpeed=0;FinishDir=1;PreviousBest=0;
    RankedFinish=!RecordPath.IsEmpty() && !Run.map.testStart;
#if WITH_EDITOR
    RankedFinish=RankedFinish && !FParse::Param(FCommandLine::Get(),TEXT("GaleCapture")) &&
        !FString(FCommandLine::Get()).Contains(TEXT("GaleView="));
    // Keep end-to-end record tests completely separate from personal bests.
    if(!GIsEditor && FParse::Param(FCommandLine::Get(),TEXT("GaleCapture")) &&
       FParse::Param(FCommandLine::Get(),TEXT("GaleRecordTest"))){
        RecordPath=FPaths::ProjectIntermediateDir()/TEXT("Checks/FinishTest.txt");
        RankedFinish=true;
    }
#endif
    Frozen=Pending=false;
    Debt=PreviousAngle=PreviousSpin=AfterGoal=0;
    Previous=At(Run.x,Run.z,Run.treeDepth());
    Motes.Reset();
    Dice.Reset();
    Present(0);
    StartMusic();
#if WITH_EDITOR
    if(Run.chuteIndex>=0 || FParse::Param(FCommandLine::Get(),TEXT("GaleStill"))) Frozen=true;
#endif
}

void AGaleMode::DressCoast(const Gale::Art::Garden& Vista)
{
    // One instance buffer per scan. FBX variants have different authored pivots.
    struct Group
    {
        UInstancedStaticMeshComponent* Component=nullptr;
        V Size,Center;
        TArray<FTransform> Instances;
    };
    TArray<Group> Groups;
    auto AddGroup=[&](const FString& Name,int32 Distance)
    {
        int32 Index=Groups.AddDefaulted();
        auto& G=Groups[Index];
        FString Path=TEXT("/Game/CoastArt/SM_")+Name+TEXT(".SM_")+Name;
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Mesh) return Index;
        auto* Part=NewObject<UInstancedStaticMeshComponent>(Stage.Get());
        Part->SetupAttachment(Stage->GetRootComponent());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetStaticMesh(Mesh);
        Part->SetCullDistances(0,Distance);
        G.Component=Part;
        G.Size=Mesh->GetBoundingBox().GetSize();
        G.Center=Mesh->GetBoundingBox().GetCenter();
        return Index;
    };
    auto Place=[&](int32 Index,V Center,V Dimensions,R Rotation)
    {
        auto& G=Groups[Index];
        if(!G.Component) return;
        V Scale=Dimensions*Unit/G.Size;
        G.Instances.Emplace(Rotation,Center-Rotation.RotateVector(G.Center*Scale),Scale);
    };
    int32 Ridge=AddGroup(TEXT("mountainside_mountainside_LOD0"),48000);
    int32 Shore=AddGroup(TEXT("coast_rocks_03_coast_rocks_03_LOD0"),24000);
    int32 Stone=Groups.Num();
    for(int32 I=1;I<=6;++I)
        AddGroup(FString::Printf(TEXT("rock_moss_set_01_rock_moss_set_01_rock%02d"),I),12000);
    int32 Fern=Groups.Num();
    for(auto Letter : {TEXT("a"),TEXT("b"),TEXT("c"),TEXT("d")})
        AddGroup(FString(TEXT("fern_02_fern_02_"))+Letter,8000);
    int32 Turf=Groups.Num();
    for(auto Type : {TEXT("medium_c"),TEXT("medium_e"),TEXT("seedling_d"),TEXT("small_c")})
        AddGroup(FString(TEXT("grass_bermuda_01_grass_bermuda_01_"))+Type,6500);

    auto* Blades=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_SpringBlades.M_SpringBlades"));
    if(Climate==2) Blades=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_AmberBlades.M_AmberBlades"));
    for(int32 I=Turf;I<Groups.Num();++I)
        if(Blades && Groups[I].Component) Groups[I].Component->SetMaterial(0,Blades);
    FRandomStream Stream(5187);
    auto Jitter=[&](double A,double B){ return A+(B-A)*Stream.FRand(); };
    auto& Course=Run.map;
    for(const auto& Prop:Course.decorations)
    {
        if(Prop.kind>=2 || (Course.marble() && Prop.kind==0 && Prop.layer<0)) continue;
        double Depth=Prop.layer>0?86.:-104.;
        if(Prop.kind==1)
        {
            Place(Fern+1,At(Prop.x,Prop.z+Prop.height*.48,Depth),V(Prop.width,48,Prop.height),R(0,0,0));
            Place(Fern+3,At(Prop.x,Prop.z+Prop.height*.32,Depth+8),V(Prop.width*.86,40,Prop.height*.68),R(0,180,0));
        }
        else for(int I=-2;I<=2;++I)
        {
            double Height=Prop.height*(1-.09*I*I);
            Place(Stone+I+2,At(Prop.x+Prop.width*.17*I,Prop.z+Height*.47,Depth),
                V(Prop.width*.37,55,Height),R(0,0,0));
        }
    }
    for(const auto& Cave:Course.caves)
        for(double X=Cave.left+24;X<Cave.left+Cave.width;X+=48)
        {
            double Floor=Cave.height(X);
            if(Floor+Cave.headroom(X)<Course.ground(X))
                Place(Stone+int(std::abs(X)/48)%6,At(X,Floor+Cave.headroom(X)*.5,-142),
                    V(95,42,Cave.headroom(X)*1.35),R(0,0,0));
        }
    if(Course.mine()){
        for(const auto& D:Course.decorations)if(D.kind==4){
            double depth=Course.galleryDepth;
            for(int I=0;I<24;++I){
                double X=D.x+Jitter(-.62,.62)*D.width,H=Jitter(18,53),Y=-depth+Jitter(-48,42);
                Place(Stone+I%6,At(X,D.z-8,Y),V(1.65*H,H*1.55,H*1.3),R(0,Jitter(0,360),0));
                Place(Fern+I%4,At(X,D.z+H*.52,Y+14),V(H*1.82,H,H),R(0,Jitter(0,360),0));
            }
        }
    }
    else if(Course.forest())
    {
        for(double X=-460;X<Course.finish+512;X+=Jitter(34,83))
        {
            if(Course.carved(X) || Course.openSpan(X) || (Course.jungle && (std::abs(X-6496)<170 || std::abs(X-Course.bridgeX)<380 || std::abs(X-(Course.second-256))<244))) continue;
            double Z=Course.blocks?Course.spawn.z-128:Course.ground(X);
            bool Ash=Course.scorched(X);
            double H=Jitter(55,205);
            Place(Stone+Stream.RandRange(0,5),At(X,Z-38,-Jitter(140,310)),V(H,H,H),R(0,Jitter(0,360),0));
            if(!Ash)
            {
                H=Jitter(38,118);
                Place(Fern+Stream.RandRange(0,3),At(X,Z+H*.28,-85),V(H*1.4,H,H),R(0,Jitter(0,360),0));
            }
        }
        for(double X=-384;!Course.blocks && X<(Course.environment?Course.finish+384:Course.beacon);X+=Jitter(3,8))
            if(!Course.scorched(X) && !Course.carved(X)) Place(Turf+Stream.RandRange(0,3),At(X,Course.ground(X)+2,-27),V(14,14,Jitter(7,15)),R(0,Jitter(0,360),0));
    }
    else
    {
    if(Course.hill() && !Course.workshop)
    {
        // Keep this outcrop independent of the random seed for the coastline.
        FRandomStream Crag(3760);
        for(auto D:Course.decks)
        {
            if(!D.terrain() || D.left<3760 || D.right>4016 || D.a<288) continue;
            for(double X=D.left;X<D.right;X+=2.5)
            {
                double Z=D.height(X,0,0);
                double H=Crag.FRandRange(5,11);
                Place(Turf+Crag.RandRange(0,3),At(X,Z+.31*H,35),V(14,11,H),R(0,0,0));
                Place(Turf+Crag.RandRange(0,3),At(X,Z+.32*H,-29),V(16,12,H),R(0,0,0));
            }
        }
        for(double X=13196;X<13502;X+=2.5)
        {
            double H=Crag.FRandRange(5,10);
            Place(Turf+Crag.RandRange(0,3),At(X,H*.31,36),V(14,11,H),R(0,0,0));
            Place(Turf+Crag.RandRange(0,3),At(X,H*.31,-29),V(16,12,H),R(0,0,0));
        }
        for(int I=0;I<12;++I)
        {
            double X=I%2?3993:3781;
            double Z=24+45*(I/2);
            Place(Stone+I%6,At(X,Z,-42),V(66,48,74),R(0,I*43,0));
            Place(Fern+I%4,At(X,Z+22,-23),V(44,40,25),R(0,I*73,0));
        }
    }
    for(double X=-420;!Course.blocks && X<Course.finish+420;X+=Jitter(42,95))
    {
        if(Course.carved(X) || Course.covered(X) || Course.byFalls(X,24)) continue;
        double Ground=Course.ground(X);
        double W=Jitter(35,97),H=Jitter(25,57);
        Place(Stone+Stream.RandRange(0,5),At(X,Ground-32-H*.55,44),
              V(W,Jitter(40,71),H),R(Jitter(-16,16),Jitter(-35,35),Jitter(-8,8)));
        if(Stream.FRand()<.67)
        {
            double Span=Jitter(26,62);
            Place(Fern+Stream.RandRange(0,3),At(X,Ground-29,68),
                  V(Span,Span,.49*Span),R(0,Jitter(0,360),0));
        }
        double Span=Jitter(36,105);
        Place(Fern+Stream.RandRange(0,3),At(X,Ground+.16*Span,-43),
              V(Span,Span,.44*Span),R(0,Jitter(0,360),0));
    }
    for(double X=-400;!Course.blocks && Climate!=3 && X<Course.finish+400;X+=Jitter(1.1,2.4))
    {
        if(Course.carved(X) || Course.covered(X)) continue;
        double H=Jitter(6,14);
        double Slope=FMath::RadiansToDegrees(std::atan((Course.ground(X+2)-Course.ground(X-2))*.25));
        Place(Turf+Stream.RandRange(0,3),At(X,Course.ground(X)+.32*H,Jitter(36,47)),
              V(13,10,H),R(Slope,0,0));
        Place(Turf+Stream.RandRange(0,3),At(X,Course.ground(X)+.33*H,Jitter(-51,-26)),
              V(16,12,H*1.35),R(Slope,Jitter(-24,24),0));
    }
    for(auto P:Vista.ledges)
    {
        V Base=FromArt(P)*Unit;
        Place(Stone+Stream.RandRange(0,5),Base-At(0,12),V(68,65,41),R(0,Jitter(0,360),0));
        for(int32 I=0;I<3;++I)
            Place(Fern+Stream.RandRange(0,3),Base+At(Jitter(-16,16),8,12),V(72,66,34),R(0,Jitter(0,360),0));
    }
    for(double X=-400;!Course.blocks && Climate!=3 && X<Course.finish+400;X+=Jitter(4,12))
    {
        if(Course.covered(X)) continue;
        double Y=Jitter(-35,40);
        double H=Jitter(2,5);
        for(int32 I=0;I<3;++I)
        {
            double AtX=X+Jitter(-3,3);
            Place(Turf+Stream.RandRange(0,3),At(AtX,Course.ground(AtX)+H*.29,Y+Jitter(-2,2)),
                  V(8,6,H),R(0,Jitter(0,360),0));
        }
    }
    Art::Garden Islands(984);
    // A broken line of headlands leaves open stretches of water between them.
    for(double X=-1100;X<Course.finish+1100;X+=Jitter(790,1210))
    {
        double Depth=Jitter(1320,2450);
        Place(Shore,At(X,-487,-Depth+330),V(865,790,215),R(0,Jitter(0,360),0));
        double H=Jitter(420,705);
        Islands.island({X,Depth,-530},Jitter(260,435),H);
        Islands.island({X+196,Depth-108,-520},Jitter(125,233),H*.71);
    }
    auto* Moss=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_IslandMoss.M_IslandMoss"));
    if(Climate==2) Moss=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_AmberRidge.M_AmberRidge"));
    if(Climate==3) Moss=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_FrostRidge.M_FrostRidge"));
    Model(Islands.peaks,false,Moss);
    // Soft drifting sea spray at different depths, well behind the playable plane.
    if(auto* Spray=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_SeaMist.M_SeaMist")))
    {
        Art::Mesh Wisps;
        Wisps.mapped=true;
        for(double X=-3400;X<Course.finish+3400;X+=Jitter(940,1570))
        {
            double Y=Jitter(1640,3600),Z=Jitter(-370,130);
            Art::Vec P{X,Y,Z},Side{Jitter(815,1680),Jitter(-185,185),Jitter(-42,42)},Rise{0,0,Jitter(85,224)};
            int K=int(Wisps.vertices.size());
            Wisps.quad(P-Side-Rise,P+Side-Rise,P+Side+Rise,P-Side+Rise,Art::chalk);
            Wisps.vertices[K+1].u=Wisps.vertices[K+2].u=1;
            Wisps.vertices[K+2].v=Wisps.vertices[K+3].v=1;
        }
        for(auto F:Course.falls)
            for(int I=0;I<5;++I)
            {
                double Height=I<3 ? -400+I*29. : F.top-(F.top+418)*(.33+.38*(I-3));
                Art::Vec P{F.x,F.lip(Course.hill())-76-I*6,Height};
                Art::Vec A{F.width*(I<3?1.18:.81),0,0},B{0,0,I<3?95.:165.};
                int K=int(Wisps.vertices.size());
                Wisps.quad(P-A-B,P+A-B,P+A+B,P-A+B,Art::chalk);
                Wisps.vertices[K+1].u=Wisps.vertices[K+2].u=1;
                Wisps.vertices[K+2].v=Wisps.vertices[K+3].v=1;
            }
        Model(Wisps,false,Spray)->SetCastShadow(false);
    }
    // Independent rocky spurs break up the skyline in front of the distant peaks.
    for(double X=-4100;X<Course.finish+4200;X+=Jitter(950,1750))
    {
        double Depth=Jitter(2600,3750);
        double H=Jitter(710,1250);
        Place(Ridge,At(X,-510+H*.5,-Depth),V(H*1.15,H*.87,H),R(Jitter(-17,17),Jitter(-28,28),Jitter(-7,7)));
        Place(Ridge,At(X+H*.41,-515+H*.34,-Depth+H*.13),V(H*.81,H*.5,H*.68),R(0,Jitter(-45,40),0));
    }
    }
    for(int32 Index=0;Index<Groups.Num();++Index)
    {
        auto& G=Groups[Index];
        if(Climate==3 && !Course.mine() && Index>=Fern) continue;
        if(G.Component)
        {
            G.Component->AddInstances(G.Instances,false,false,false);
            G.Component->RegisterComponent();
        }
    }
}


void AGaleMode::BuildCoast()
{
    auto& Course=Run.map;
    auto* Bark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_palm_tree_bark.M_palm_tree_bark"));
    auto* Leaves=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_PalmFrond.M_PalmFrond"));
    auto* Mountain=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_aerial_grass_rock.M_aerial_grass_rock"));
    if(Climate==3) Mountain=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_FrostRidge.M_FrostRidge"));
    if(Climate==2) Mountain=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_AmberRidge.M_AmberRidge"));
    if(Climate==2) Leaves=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_Maple.M_Maple"));
    PalmBark=nullptr;
    PalmLeaves=nullptr;
    if(Climate<2)
    {
        auto WindMaterial=[this](const TCHAR* Path)
        {
            auto* Base=LoadObject<UMaterialInterface>(nullptr,Path);
            auto* Instance=Base ? UMaterialInstanceDynamic::Create(Base,this) : nullptr;
            if(Instance) Instance->SetScalarParameterValue(TEXT("Season"),Climate);
            return Instance;
        };
        PalmBark=WindMaterial(TEXT("/Game/CoastArt/M_WindBark.M_WindBark"));
        PalmLeaves=WindMaterial(TEXT("/Game/CoastArt/M_WindLeaves.M_WindLeaves"));
        if(PalmBark) Bark=PalmBark.Get();
        if(PalmLeaves) Leaves=PalmLeaves.Get();
    }
    auto AddPalms=[&](const Art::Garden& Garden)
    {
        if(!Garden.trunks.indices.empty()) Model(Garden.trunks,false,Bark);
        if(!Garden.fronds.indices.empty()) Model(Garden.fronds,false,Leaves);
    };
    if(!MeadowBackdrop){
        Art::Garden Vista(26,Climate);
        if(Course.forest())
        {
            #include "JungleScene.inl"
        }
        else if(!Course.mine())
        {
        Vista.vista(Course);
        if(!Vista.m.indices.empty()) Model(Vista.m);
        Model(Vista.peaks,false,Mountain);
        AddPalms(Vista);
        }
        DressCoast(Vista);
    }
    if((!MeadowBackdrop && !Course.mine()) || !Course.falls.empty()){
        Art::Garden Sea(606);
        if(MeadowBackdrop || Course.mine()) Sea.waterfalls(Course);
        else Sea.water(Course);
        auto* WaterMesh=Model(Sea.m,true);
        WaterMesh->SetCastShadow(false);
        WaterMesh->SetBoundsScale(1.15f);
    }
    {
        Art::Garden Track(377);
        Track.track(Course);
        if(Course.meadow()){
            for(const auto& bank:Course.decks){
                if(!bank.block() || bank.type==31 || std::abs(bank.b-bank.a)>bank.right-bank.left)continue;
                if(Course.vaultAt((bank.left+bank.right)*.5,(bank.a+bank.b)*.5))continue;
                double slope=(bank.b-bank.a)/(bank.right-bank.left);
                for(double at=std::ceil(bank.left/4)*4;at+2<bank.right;at+=4)
                    Track.springVerge({at,-29,bank.height(at,0,0)},slope);
                for(double at=std::ceil(bank.left/14)*14;at<bank.right;at+=14)
                    if(Track.randIn(0,1)<.55)
                        Track.springFlowers({at,26,bank.height(at,0,0)-2},Track.randIn(.53,1.1));
            }
        }
        Model(Track.m);
    }
    const TCHAR* GroundAssets[]={TEXT("M_SpringTurf"),TEXT("M_RainTurf"),TEXT("M_AmberTrail"),TEXT("M_snow_02")};
    FString LawnPath=FString::Printf(TEXT("/Game/CoastArt/%s.%s"),GroundAssets[Climate],GroundAssets[Climate]);
    auto* Lawn=LoadObject<UMaterialInterface>(nullptr,*LawnPath);
    auto* Cliff=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_cliff_side.M_cliff_side"));
    if(Climate==3) Cliff=Mountain;
    auto* Ash=Course.forest() ? LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_brown_mud_leaves_01.M_brown_mud_leaves_01")) : nullptr;
    // Batch the coastline in 20.48 m chunks for independent view culling.
    for(int I=-512;!Course.blocks && I<Course.finish+400;I+=512)
    {
        Art::Garden Part(unsigned(I+555),Climate);
        Part.coast(Course,I,I+512);
        Model(Part.m);
        AddPalms(Part);
        Art::Garden Turf(0);
        Turf.turf(Course,I,I+512);
        Model(Turf.m,false,Ash && Course.scorched(I) ? Ash : Lawn,true);
        Art::Garden Wall(0);
        Wall.cliff(Course,I,I+512);
        Model(Wall.m,false,Cliff);
    }
    auto Blades=Art::rotor();
    Art::Mesh Poles;
    for(int I=-1;!Course.mine() && !Course.meadow() && !Course.forest() && I<Course.finish/1180+1;++I)
    {
        double X=1180*I+237,Z=(Course.blocks?Course.spawn.z:Course.ground(X))+318;
        Poles.tube({X,948,-480},{X,948,Z},23,10,Art::ivory);
        auto* Fan=Model(Blades);
        Fan->SetRelativeLocation(At(X,Z,-918));
        Fans.Add(Fan);
    }
    if(!Poles.indices.empty()) Model(Poles);
    auto Tuft=Art::grass();
    for(int I=0;I<(Course.meadow() || Course.blocks || Course.forest() || Climate>=2 ? 0 : 28);++I)
    {
        auto* Plant=Model(Tuft);
        Plant->SetCastShadow(false);
        Reeds.Add(Plant);
    }
    auto Drone=Art::sentinel();
    Art::Mesh crab[3];
    bool imported=!Course.workshop && !Course.jungle && Course.hill() && LoadStatue(TEXT("Courses/Crab.bin"),crab);
    for(size_t I=0;I<Run.dead.size();++I)
    {
        bool detailed=imported && Course.foes[I].kind==Gale::Kind::Crab;
        Guards.Add(Course.jungle || Course.workshop ? Model(Art::jungleRobot(Course.foes[I].kind,Course.foes[I].hanging)) : detailed ? Model(crab[0]) : Course.hill() ? Model(Art::machine(Course.foes[I].kind)) : Model(Drone));
        if(!Course.hill()) continue;
        auto kind=Course.foes[I].kind;
        auto moving=Art::machinePart(kind);
        for(double side:{-1.,1.})
        {
            if(kind==Gale::Kind::Caterpillar){
                moving=Art::Mesh{};
                Art::crawlerShell(moving,0,side<0);
            }
            if(moving.indices.empty()) { GuardParts.Add(nullptr); continue; }
            auto* part=Model(detailed ? crab[side<0?1:2] : moving);
            part->AttachToComponent(Guards.Last().Get(),FAttachmentTransformRules::KeepRelativeTransform);
            bool wing=kind==Gale::Kind::Wasp,wheel=kind==Gale::Kind::Crawler;
            part->SetRelativeLocation(At(side*(wing?3.:9.),wing?9.:wheel?-9.:1.,wing?2.:0.));
            if(!detailed && kind!=Gale::Kind::Caterpillar) part->SetRelativeScale3D(V(side,1,1));
            GuardParts.Add(part);
        }
    }
    BuildHill();
    BuildPower();
    Pilot=Model(Art::courier());
    Shell=Model(RunnerParts.Num()==5 ? Art::curled() : Art::tyre(true));
    Wheel=Model(Art::tyre(false));
    auto Ring=Art::token();
    // Reserve enough slots for the densest 1560-unit view plus all scatter rings.
    size_t MaxCount=0,First=0;
    for(size_t I=0;I<Course.trail.size();++I)
    {
        while(Course.trail[I].x-Course.trail[First].x>1560) ++First;
        MaxCount=std::max(MaxCount,I-First+1);
    }
    for(size_t I=0;I<MaxCount+Run.drops.size();++I)
    {
        auto* Token=Model(Ring);
        Token->SetCastShadow(false);
        RingPool.Add(Token);
    }
    auto* Sparks=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_Sparks.M_Sparks"));
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    FLinearColor Tints[]={FLinearColor(4,.98f,.12f),FLinearColor(.14f,2,2.4f),FLinearColor(.54f,1.24f,1.6f)};
    for(int I=0;I<3;++I)
    {
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(Stage.Get());
        Batch->SetupAttachment(Stage->GetRootComponent());
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(false);
        Batch->SetStaticMesh(I==2 ? Sphere : Cube);
        if(Sparks)
        {
            auto* Tint=UMaterialInstanceDynamic::Create(Sparks,this);
            Tint->SetVectorParameterValue(TEXT("Tint"),Tints[I]);
            Batch->SetMaterial(0,Tint);
        }
        Transforms[I].Init(FTransform(R::ZeroRotator,V(0,0,-3600),V::ZeroVector),Capacity);
        Batch->AddInstances(Transforms[I],false,false,false);
        Batch->RegisterComponent();
        Particles.Add(Batch);
    }
}

void AGaleMode::Emit()
{
    auto Spawn=[this](V P,V Speed,int Ttl,int Style)
    {
        if(Motes.Num()<300) Motes.Add(FGaleMote{P,Speed,Run.ticks,Ttl,Style});
    };
    if(std::abs(Run.vx)>7 || Run.charge>0)
    {
        auto C=Run.center();
        double A=Run.tilt,Dir=Run.vx<0 ? 1 : -1;
        V Speed=At(std::cos(A)*Dir*2.7,std::sin(A)*Dir*2.7);
        Spawn(At(C.x,C.z,2)+At(Dice.FRandRange(-4,4),Dice.FRandRange(-7,7)),Speed,12,1);
    }
    uint32 Played=0;
    for(auto Event:Run.events)
    {
        using Gale::Cue;
        // Short original effects. Keep audio randomness out of the replay.
        uint32 Bit=1u<<static_cast<unsigned>(Event.cue);
        if(Run.map.hill() && !(Played&Bit) && GetWorld()->AllowAudioPlayback())
        {
            Played|=Bit;
            constexpr int Rate=24000;
            float StartHz=360, EndHz=980, Seconds=.15f, Noise=0;
            switch(Event.cue)
            {
            case Cue::Splash: StartHz=780; EndHz=130; Noise=.93f; Seconds=.28f; break;
            case Cue::Ring: StartHz=1450; EndHz=2140; Seconds=.11f; break;
            case Cue::Boost: StartHz=125; EndHz=1480; Seconds=.21f; break;
            case Cue::Hit: StartHz=660; EndHz=80; Noise=.35f; break;
            case Cue::Crash: StartHz=190; EndHz=42; Noise=.78f; Seconds=.23f; break;
            case Cue::Save: StartHz=820; EndHz=1780; Seconds=.24f; break;
            case Cue::Goal: case Cue::Lap: StartHz=220; EndHz=1820; Seconds=.33f; break;
            default: break;
            }
            FRandomStream Fx(31);
            TArray<int16> Samples;
            Samples.SetNumUninitialized(FMath::RoundToInt(Seconds*Rate));
            double Phase=0;
            for(int32 N=0;N<Samples.Num();++N)
            {
                float U=float(N)/Samples.Num();
                Phase+=2*PI*FMath::Lerp(StartHz,EndHz,U*(2-U))/Rate;
                double Value=(1-Noise)*std::sin(Phase)+Noise*Fx.FRandRange(-1.f,1.f);
                Samples[N]=int16(7900*Value*FMath::Min(1.f,N/64.f)*(1-U));
            }
            auto* Wave=NewObject<USoundWaveProcedural>();
            Wave->SetSampleRate(Rate);
            Wave->NumChannels=1;
            Wave->Duration=Seconds;
            Wave->bLooping=false;
            Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
            if(auto* Audio=UGameplayStatics::SpawnSound2D(this,Wave))
                Audio->FadeOut(Seconds,0.f);
        }
        if(Event.cue==Cue::Save) Notice(Run.map.jungle && Run.drainTick==Run.ticks?TEXT("GATE OPEN"):TEXT("CHECKPOINT"));
        if(Event.cue==Cue::Lap) Notice(Run.map.hill()?TEXT("FULL CIRCLE"):TEXT("FULL CIRCLE   +500"));
        int Count=Event.cue==Cue::Ring ? 7 : Event.cue==Cue::Goal ? 90 : 22;
        for(int I=0;I<Count;++I)
        {
            double Angle=Dice.FRandRange(0,6.2832f);
            double Speed=Dice.FRandRange(1,Event.cue==Cue::Goal ? 9.f : 4.f);
            V Delta=At(std::cos(Angle)*Speed,std::sin(Angle)*Speed+1.6,Dice.FRandRange(-1,1));
            int Style=(Event.cue==Cue::Jump || Event.cue==Cue::Boost) ? 1 : 0;
            if(Event.cue==Cue::Splash)
            {
                Style=2;
                Delta=At(std::cos(Angle)*Speed*1.25,1.8+Speed,Dice.FRandRange(-1,1));
            }
            Spawn(At(Event.where.x,Event.where.z,6),Delta,Dice.RandRange(13,28),Style);
        }
    }
}

void AGaleMode::ShowMotes(double Time)
{
    int Used[3]={};
    auto Dot=[&](int Type,V Position,double Radius,double Stretch,double Tilt)
    {
        if(Used[Type]>=Capacity) return;
        auto& Transform=Transforms[Type][Used[Type]++];
        Transform=FTransform(R(Tilt,0,0),Position,V(Stretch,1,1)*(Radius*Unit/100.));
    };
    Motes.RemoveAllSwap([Time](const FGaleMote& P){return Time*60-P.Birth>=P.Duration;});
    for(auto& P:Motes)
    {
        double Age=std::max(0.,Time*60-P.Birth);
        double Size=(1-Age/P.Duration)*3.2;
        if(Size<=0) continue;
        Dot(P.Style,P.Start+P.Velocity*Age-At(0,.068*Age*Age),Size,
            P.Style==1 ? 4.8 : 1.65,FMath::RadiansToDegrees(std::atan2(P.Velocity.Z,P.Velocity.X)));
    }
    if(Run.map.jungle)
        for(auto& d:Run.map.decks)
        {
            if(d.type!=Gale::MistStone || std::abs(d.left-Run.x)>360 || !d.present(Run.ticks)) continue;
            for(int j=0;j<14;++j)
            {
                double t=std::fmod(Time*2.7+j*.378,1.);
                Dot(2,At(d.left+29+((j%2)?1:-1)*(26+t*17),d.a+34*t-66*t*t,30),1.7-t,2,-65);
            }
        }
    if(Run.map.jungle && Run.ticks-Run.blastTick<17)
        for(int I=0;I<70;++I)
        {
            double T=Run.ticks-Run.blastTick;
            Dot(I%2,At(Run.blastX-6*I,354+(17-T)*(.8+.8*std::sin(I*4+T)),18),12-T*.6,1.7,70);
        }
    if(Run.map.jungle && Run.raidEnd>=0)
        for(int I=0;I<10;++I)
        {
            double T=Run.ticks-Run.raidEnd-2*I;
            if(T>0 && T<54)
                Dot(0,At(Run.map.beacon+76+T*(I-5),Run.map.ground(Run.map.beacon)+78+T*(5-.125*T),-7*T),5,3,80-3*T);
        }
    if(Run.submerged())
        for(int I=0;I<36;++I)
        {
            double Age=std::fmod(Time*.6+.343*I,1.);
            Dot(2,At(Run.x+std::sin(I*2.7)*206+Age*18,Run.z+Age*156,-36),1.6,1,0);
        }
    if(Run.map.jungle && Run.arenaTime && Run.health)
    {
        auto Ship=Run.craft();
        if(!Run.mini() && Run.waterPhase()>=0 && Run.waterPhase()<160)
        {
            double Curtain=std::clamp(std::min(Run.waterPhase(),160-Run.waterPhase())/24.,0.,1.);
            for(int I=0;I<48;++I)
            {
                double U=std::fmod(I*.38197+Time*1.8,1.);
                double Side=I%2?1.:-1.;
                Dot(2,At(Ship.x+Side*(12+44*Curtain+9*std::sin(I*2.7)),Ship.z+46-132*U*U,-44),
                    (3.4-2.2*U)*Curtain,3.8,90+Side*11);
            }
        }
        for(const auto& Shot:Run.shots) if(Shot.owner==-2)
            for(int I=0;I<9;++I)
                Dot(0,At(Shot.p.x-I*Shot.dx,Shot.p.z-I*Shot.dz,4),7.-I*.74,1.3,0);
        double Length=Run.flameReach();
        for(int I=0;I<70 && Length>0;++I)
        {
            double U=std::fmod(I*.617+Time*4,1.);
            Dot(0,At(Ship.x-Run.fireSide()*(35+Length*U),Ship.z-8+std::sin(I*2.7+Time*12)*(4+6*U),7),
                4-2*U,3,0);
        }
        if(!Run.mini() && Run.waterPhase()>=40 && Run.waterPhase()<84)
            for(int I=0;I<24;++I)
            {
                double A=Time*9+I*Gale::tau/24;
                double Radius=(84-Run.waterPhase())*.45;
                Dot(0,At(Ship.x+Radius*std::cos(A),Ship.z-16+Radius*std::sin(A),31),3,1,0);
            }
    }
    if(Run.map.jungle && !Run.submerged() && Run.passageIndex<0 && std::abs(Run.x-Run.map.bridgeX)>420 && Run.raidEnd>=0)
    {
        for(int I=0;I<103;++I)
        {
            double X=Run.x+std::remainder(I*183.52-Run.x,920.);
            if(X<Run.map.beacon) continue;
            double Age=std::fmod(Time*(.45+.16*(I%4))+I*.813,1.);
            Dot(0,At(X-55*Age,Run.map.ground(X)+Age*315,-72-I%160),1.7*(1.-Age),3,104);
        }
    }
    if(Climate==1)
    {
        for(int I=0;I<62;++I)
        {
            double Phase=Time*5.+I*.618;
            double Age=Phase-std::floor(Phase);
            double X=Run.x+std::remainder(I*178.43+std::floor(Phase)*79.-Run.x,920.);
            double Z=Run.map.ground(X)+1.+Age*(1.-Age)*15.;
            Dot(2,At(X-Age*6,Z,37*std::sin(I*2.81)),(1.-Age)*1.12,1.3,46.-Age*88.);
        }
    }
    for(auto Fall:Run.map.falls)
    {
        if(std::abs(Run.x-Fall.x)>1450) continue;
        for(int J=0;J<38;++J)
        {
            double U=std::fmod(J*.618+Time*(.6+.06*(J%6)),1.);
            double X=Fall.x+std::sin(J*1.72)*Fall.width*.49;
            double Y=-Fall.lip(Run.map.hill())+24;
            Dot(2,At(X,Fall.top-9-U*U*(Fall.top+437),Y+58*U),1.+J%3,2.4,90);
            Dot(2,At(X+22*U,-431+U*(1-U)*237,Y+70+U*48),6*(1-U)+1,1,0);
        }
    }
    for(int I=0;I<3;++I)
    {
        auto* Batch=Particles[I].Get();
        if(Batch->IsVisible()!=(Used[I]>0)) Batch->SetVisibility(Used[I]>0);
        if(!Used[I]) continue;
        for(int J=Used[I];J<Capacity;++J) Transforms[I][J].SetScale3D(V::ZeroVector);
        Batch->BatchUpdateInstancesTransforms(0,Transforms[I],false,true,true);
    }
}

void AGaleMode::Tick(float Seconds)
{
    Super::Tick(Seconds);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC || !Camera) return;
    auto Held=[PC](FKey Key){return PC->IsInputKeyDown(Key);};
    auto Tap=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(Tap(EKeys::Home) && ReadSeries()){
        Series.current.clear();Series.completed.clear();
        LoadTrack(6,Series.next(false,0));return;
    }
    if(Tap(EKeys::U)) {LoadTrack(6);return;}
    static const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
        EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    static const FKey Pad[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,
        EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine,EKeys::NumPadZero};
    for(int32 I=0;I<10;++I){
        if(!Tap(Numbers[I]) && !Tap(Pad[I]))continue;
        if(I<5 && (Held(EKeys::LeftShift) || Held(EKeys::RightShift))) LoadTrack(I==4?5:I);
        else if(!ReadSeries()) Notice(TEXT("Studio: publish the level tabs first"));
        else if(I>=int32(Series.levels.size())) Notice(FString::Printf(TEXT("Studio: tab %d is not published"),I+1));
        else LoadTrack(6,I);
        return;
    }
    if(Tap(EKeys::L)) {LoadTrack(4);return;}
    if(Tap(EKeys::F))
    {
        Flashes=!Flashes;
        Notice(Flashes ? TEXT("Lightning on") : TEXT("Lightning off"));
        if(!Flashes && Bolt) {Bolt->SetVisibility(false);Sun->SetIntensity(1.6f);}
    }
    if(Tap(EKeys::Gamepad_RightShoulder)) {LoadTrack(Active==3 ? 5 : Active>3 ? 0 : Active+1);return;}
    if(!Ready) return;
    if(Tap(EKeys::R) || Tap(EKeys::Gamepad_Special_Right))
    {
        Run.restart();
        Message.Reset();
        ResetView();
        return;
    }
    if(Tap(EKeys::P) || Tap(EKeys::Gamepad_Special_Left)) Frozen=!Frozen;
    if(Tap(EKeys::Q) || Tap(EKeys::Gamepad_LeftShoulder))
    {
        Balanced=!Balanced;
        PC->ConsoleCommand(Balanced ? TEXT("r.ScreenPercentage 75") : TEXT("r.ScreenPercentage 100"),false);
        Notice(Balanced ? TEXT("RESOLUTION   /   75%") : TEXT("RESOLUTION   /   100%"));
    }
#if WITH_EDITOR
    if(!GIsEditor && FParse::Param(FCommandLine::Get(),TEXT("GaleCapture")))
    {
        static int frames=0;
        // Compare a scrolling capture to a still at exactly the same world X.
        double ScrollStep=0;
        if(Frozen && FParse::Value(FCommandLine::Get(),TEXT("GaleScrollStep="),ScrollStep))
        {
            Run.x+=ScrollStep;
            Present(0);
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("GaleMusicTest"))){
            if(frames==4)Run.invincible=600;
            if(frames==8)Run.rings=100;
            if(frames==61)Run.invincible=0;
            if(frames==66)Run.arenaTime=1;
            if(frames==73)Run.arenaTime=0;
        }
        if(frames==30 && FParse::Param(FCommandLine::Get(),TEXT("GaleJump"))) Pending=true;
        if(++frames==80 || frames==114) FScreenshotRequest::RequestScreenshot(false);
        if(frames==140) FPlatformMisc::RequestExit(false);
    }
#endif
    if(Frozen || Run.won)UpdateMusic(Seconds);
    if(Frozen) return;
    if(Run.won)
    {
        if(AfterGoal>=(FinishBoard?4.9:.6)){
            bool random=Tap(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::X);
            bool advance=Tap(EKeys::Gamepad_FaceButton_Bottom)||Tap(EKeys::Enter);
#if WITH_EDITOR
            if(!GIsEditor && FParse::Param(FCommandLine::Get(),TEXT("GaleCapture"))){
                advance|=FParse::Param(FCommandLine::Get(),TEXT("GaleNextTest"));
                random|=FParse::Param(FCommandLine::Get(),TEXT("GaleShuffleTest"));
            }
#endif
            if(random || advance){
                ReadSeries();
                int next=Series.next(random,FMath::Rand());
                if(next>=0)LoadTrack(6,next);
                else Notice(TEXT("No other playable level. Publish a finish pole or boss."));
                return;
            }
        }
        if(FinishBoard){
            AfterGoal+=Seconds;
            double t=std::min(1.,AfterGoal/.72);
            double brake=1.-std::pow(1.-t,2.+std::min(2.,std::abs(FinishSpeed)/6.));
            Run.x=FMath::Lerp(FinishX,Run.map.goal.x+FinishDir*64.,brake);
            Run.z=FMath::Lerp(FinishZ,Run.map.goal.z,FMath::SmoothStep(0.,1.,t));
            Run.vx=FinishSpeed*(1.-t)*(1.-t);
            Run.skid=t<1.;
            Present(Seconds);
            return;
        }
        if(AfterGoal<.6)
        {
            AfterGoal+=Seconds;
            ShowMotes(Run.ticks/60.+AfterGoal);
        }
        return;
    }
    float Stick=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    bool Left=Stick<-.25f || Held(EKeys::Gamepad_DPad_Left) || Held(EKeys::A) || Held(EKeys::Left);
    bool Right=Stick>.25f || Held(EKeys::Gamepad_DPad_Right) || Held(EKeys::D) || Held(EKeys::Right);
    if(Tap(EKeys::A) || Tap(EKeys::Left) || Tap(EKeys::Gamepad_DPad_Left)) Run.facing=-1;
    if(Tap(EKeys::D) || Tap(EKeys::Right) || Tap(EKeys::Gamepad_DPad_Right)) Run.facing=1;
    bool Down=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY)<-.5f || Held(EKeys::Gamepad_DPad_Down)
        || Held(EKeys::S) || Held(EKeys::Down) || Held(EKeys::Gamepad_FaceButton_Right);
    bool Jump=Held(EKeys::SpaceBar) || Held(EKeys::Gamepad_FaceButton_Bottom);
#if WITH_EDITOR
    if(!GIsEditor && FParse::Param(FCommandLine::Get(),TEXT("GaleJump"))) Jump=true;
#endif
    Pending |= Tap(EKeys::SpaceBar) || Tap(EKeys::Gamepad_FaceButton_Bottom);
    Debt+=std::min(double(Seconds),.25)*60;
    while(Debt>=1 && !Run.won)
    {
        Previous=At(Run.x,Run.z,Run.treeDepth());
        PreviousAngle=Run.tilt;
        PreviousSpin=Run.rotation;
        const int PriorLives=Run.lives;
        Run.step({int(Right)-int(Left),Down,Jump,Pending});
        if(!Run.ticks)StartMusic();
        else for(int i=PriorLives;i<Run.lives;++i)MusicLife();
        if(Run.won)Series.finish();
        if(Run.won && FinishBoard){
            FinishX=Run.x;FinishZ=Run.z;FinishSpeed=Run.vx;
            FinishDir=Run.vx==0?Run.facing:Run.vx>0?1:-1;
            Run.facing=FinishDir;Run.grounded=true;
            Run.shield=0;Run.rolling=Run.attack=false;Run.charge=Run.tilt=Run.vz=0;
            if(RankedFinish){
                FString prior;
                if(FFileHelper::LoadFileToString(prior,*RecordPath))
                    PreviousBest=FMath::Max(0,FCString::Atoi(*prior));
                if(!PreviousBest || Run.ticks<PreviousBest)
                    if(!FFileHelper::SaveStringToFile(FString::FromInt(Run.ticks),*RecordPath))
                        RankedFinish=false;
            }
        }
        if(!Run.ticks) Motes.Reset();
        Emit();
        Pending=false;
        --Debt;
    }
    Present(Seconds);
    UpdateMusic(Seconds);
}

#include "Power.inl"

void AGaleMode::Present(float Seconds)
{
    auto& Course=Run.map;
    double Lerp=Run.won ? 1 : Debt;
    double T=std::max(0.,Run.ticks-1+Lerp)/60.;

    V Position=At(Run.x,Run.z,Run.treeDepth());
    double Tilt=Run.tilt,Spin=Run.rotation;
    if(Seconds && !Run.won && V::Dist(Position,Previous)<32*Unit)
    {
        Position=FMath::Lerp(Previous,Position,Lerp);
        Tilt=PreviousAngle+std::remainder(Tilt-PreviousAngle,Gale::tau)*Lerp;
        Spin=FMath::Lerp(PreviousSpin,Spin,Lerp);
    }

    double Pitch=FMath::RadiansToDegrees(Tilt);
    V Axis=At(-std::sin(Tilt),std::cos(Tilt));
    if(Run.corkIndex>=0){
        double angle=Course.corks[Run.corkIndex].phaseAt(Run.x);
        Axis=At(0,std::cos(angle),-std::sin(angle));
    }
    V Center=Position+Axis*17;
    PresentPower(Center,T);
    bool Curl=Run.rolling || Run.attack || Run.charge>0;
    bool Visible=!Run.shield || Run.ticks%8<5;
    PresentHill(Position,Pitch,T,Visible && !Curl);
    Pilot->SetVisibility(RunnerParts.Num()!=5 && Visible && !Curl);
    Wheel->SetVisibility(RunnerParts.Num()!=5 && Visible && !Curl);
    Shell->SetVisibility(Visible && Curl);
    Pilot->SetRelativeScale3D(V(Run.facing,1,1));
    Pilot->SetRelativeLocationAndRotation(Center,R(Pitch-Run.vx*.6,0,0));
    Wheel->SetRelativeLocationAndRotation(Position+Axis*10,R(Pitch-Spin*1.7,0,0));
    Shell->SetRelativeLocationAndRotation(Center,R(Pitch-Spin,0,0));
    for(auto& Fan:Fans)
        if(std::abs(Fan->GetRelativeLocation().X-Position.X)<1900*Unit)
            Fan->SetRelativeRotation(R((Climate==1 ? 118. : 31.)*T+Fan->GetRelativeLocation().X*.05,0,0));
    for(int I=0;I<Reeds.Num();++I)
    {
        double X=(std::floor(Run.x/70)+I-14)*70+22;
        double Bank=FMath::RadiansToDegrees(std::atan((Course.ground(X+5)-Course.ground(X-5))*.1));
        Reeds[I]->SetVisibility(!Course.covered(X) && !Course.carved(X));
        Reeds[I]->SetRelativeLocationAndRotation(At(X,Course.ground(X)-7,39),R(Bank+(Climate==1 ? 22 : 5)*std::sin(2.4*T+.05*X),0,0));
    }
    int Count=0;
    auto Token=[&](double X,double Z,double A)
    {
        if(Count>=RingPool.Num()) return;
        auto* Ring=RingPool[Count++].Get();
        if(!Ring->IsVisible()) Ring->SetVisibility(true);
        Ring->SetRelativeLocationAndRotation(At(X,Z),R(0,A,0));
    };
    auto It=std::lower_bound(Course.trail.begin(),Course.trail.end(),Run.x-780,
        [](Gale::Point P,double X){return P.x<X;});
    for(;It!=Course.trail.end() && It->x<=Run.x+780;++It)
        if(!Run.taken[It-Course.trail.begin()]) Token(It->x,It->z,51*std::sin(T*4+It->x*.009));
    for(auto D:Run.drops) if(D.ttl) Token(D.x,D.z,T*300);
    for(;Count<RingPool.Num();++Count)
        if(RingPool[Count]->IsVisible()) RingPool[Count]->SetVisibility(false);
    for(int I=0;I<Guards.Num();++I)
    {
        bool Show=!Run.dead[I] && (Course.hill() ? Run.patrols[I].active && !Run.patrols[I].hidden && std::abs(Run.patrols[I].x-Run.x)<890 : std::abs(Course.guards[I]-Run.x)<890);
        if(Guards[I]->IsVisible()!=Show) Guards[I]->SetVisibility(Show,true);
        if(!Show) continue;
        auto G=Run.guard(I);
        double nod=7*std::cos(2*T+I);
        if(Course.hill())
        {
            auto& foe=Run.patrols[I];
            if(Run.ticks && std::abs(foe.previous.x-G.x)<10 && std::abs(foe.previous.z-G.z)<12)
            {
                G.x=FMath::Lerp(foe.previous.x,G.x,Lerp);
                G.z=FMath::Lerp(foe.previous.z,G.z,Lerp);
            }
            Guards[I]->SetRelativeScale3D(V(-foe.direction,1,1));
            auto kind=Course.foes[I].kind;
            if(kind==Gale::Kind::Bat)nod=foe.steps?0.:180.;
            else if(kind==Gale::Kind::Caterpillar)nod=0;
            else if(kind==Gale::Kind::Missile || kind==Gale::Kind::Ambush)
            {
                double u=foe.reveal();
                Guards[I]->SetRelativeScale3D(V(-foe.direction*u,u,u));
                nod=foe.cruising ? 0. : 31.*foe.direction;
            }
            else if(kind==Gale::Kind::Fish)
                nod=180.*std::clamp((foe.steps-75.)/12.,0.,1.);
            else if(kind==Gale::Kind::Wasp)
                nod=foe.rest && foe.reload ? -22.*foe.direction : 2*std::sin(T*14+I);
            else if(kind==Gale::Kind::Crawler || kind==Gale::Kind::Crab || kind==Gale::Kind::Monkey)
                nod=0;
            for(int j=0;j<2;++j)
            {
                auto* part=GuardParts[2*I+j].Get();
                if(!part) continue;
                double side=j?1.:-1.;
                double angle=0;
                if(kind==Gale::Kind::Bat){
                    part->SetRelativeLocation(At(side*6,1));
                    angle=side*(foe.steps?40.*std::sin(T*38+I):-76.);
                }
                if(kind==Gale::Kind::Caterpillar)
                    part->SetRelativeLocation(At(side*16,j?foe.tailOffset:foe.headOffset));
                if(kind==Gale::Kind::Wasp)
                    angle=side*(39.+34.*std::sin(T*51+I));
                if(kind==Gale::Kind::Crab)
                    angle=side*(foe.rest && foe.reload<=12 ? 24.*std::clamp(std::min(55.-foe.rest,foe.rest-12.)/10.,0.,1.) : 5.*std::sin(T*14+j*3.14));
                if(kind==Gale::Kind::Crawler)
                    angle=FMath::RadiansToDegrees(G.x/7.)*foe.direction;
                part->SetRelativeRotation(R(angle,0,0));
            }
        }
        Guards[I]->SetRelativeLocationAndRotation(At(G.x,G.z),R(nod,0,0));
    }
    ShowMotes(T+AfterGoal);
    // Follow the player through the arc without locking onto its centre.
    V Target=Position+At(Run.loop>=0 ? 0 : Run.vx*10,123,460+std::abs(Run.vx)*6);
    float Lens=67;
    bool fixedView=Course.cameraMode && Run.passageIndex<0 && Run.chuteIndex<0 && !Run.arenaTime;
    if(fixedView){
        // Keep the vertical span constant across window sizes. The focal
        // distance stays fixed so the foreground doesn't clip into the lens.
        int32 width=0,height=0;
        if(auto* controller=GetWorld()->GetFirstPlayerController())controller->GetViewportSize(width,height);
        double aspect=height>0 && width>0?double(width)/height:16./9;
        double span=Course.cameraMode==1?224.:Course.cameraMode==2?240.:272.;
        Lens=float(FMath::RadiansToDegrees(2.*std::atan(span*aspect/(2.*465.))));
        Target=Position+At(Run.loop>=0?0:Run.vx*8,76+std::clamp(Run.vz*3.,-28.,30.),460);
        if(Run.corkIndex>=0)Target.Y=460*Unit;
    }
    auto* lensCamera=Camera->GetCameraComponent();
    lensCamera->SetFieldOfView(Seconds?FMath::FInterpTo(lensCamera->FieldOfView,Lens,Seconds,7.f):Lens);
    if(Run.passageIndex>=0)
    {
        auto& Path=Course.passages[Run.passageIndex];
        auto Ahead=Path.sample(Run.travelled+64);
        Target=At(Path.spiral?6496.:Run.x+.45*(Ahead.x-Run.x),Run.z+97+.5*(Ahead.z-Run.z),540);
    }
    if(Course.jungle && Run.arenaTime && Run.defeat<100)
        Target=At(Run.arenaCenter(),Course.ground(Run.arenaCenter())+155,498);
    if(Run.launchTime>0 && !fixedView)
        Target=Position+At(50,123+Run.vz*6,535);
    if(Run.chuteIndex>=0)
    {
        auto ahead=Run.chuteAhead(92);
        Target=Position+At((ahead.x-Run.x)*.65,111+(ahead.z-Run.z-17)*.65,520);
    }
#if WITH_EDITOR
    // Repeatable camera sweep to inspect platform depth and texture stability.
    static const bool CheckPan=FParse::Param(FCommandLine::Get(),TEXT("GalePan"));
    if(CheckPan) Target+=At(220*std::sin(T*1.6),35*std::cos(T),70*std::sin(T));
#endif
    V Pos=Camera->GetActorLocation();
    if(!Seconds || V::Dist(Pos,Target)>Unit*800) Pos=Target;
    else Pos=FMath::VInterpTo(Pos,Target,Seconds,9.f);
    double zoom=0;
    if(FinishBoard && Run.won){
        zoom=FMath::SmoothStep(.3,2.7,AfterGoal);
        int32 w=0,h=0;
        if(auto* pc=GetWorld()->GetFirstPlayerController())pc->GetViewportSize(w,h);
        double aspect=w>0 && h>0?double(w)/h:16./9;
        double span=std::max(132.,156./aspect);
        double finalLens=FMath::RadiansToDegrees(2.*std::atan(span*aspect/920.));
        lensCamera->SetFieldOfView(float(FMath::Lerp(double(Lens),finalLens,zoom)));
        V focus=At(Course.goal.x+FinishDir*14.,Course.goal.z+46.,460.);
        Pos=FMath::Lerp(Target,focus,zoom);
    }
    // Clamp the visible world span after smoothing, including the finish zoom.
    if(Course.viewRight>Course.viewLeft){
        double distance=std::abs(Pos.Y/Unit)/std::cos(FMath::DegreesToRadians(8.*(1.-zoom)));
        double halfWidth=distance*std::tan(FMath::DegreesToRadians(double(lensCamera->FieldOfView)*.5));
        Pos.X=Unit*Course.cameraX(Pos.X/Unit,halfWidth);
    }
    Camera->SetActorLocationAndRotation(Pos,R(-8*(1.-zoom),-90,0));
    UpdateWeather(T,Pos);
}

void AGaleHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Mode=GetWorld()->GetAuthGameMode<AGaleMode>();
    if(!Mode || !Canvas || (Mode->Frozen && !FParse::Param(FCommandLine::Get(),TEXT("GaleHUD")))) return;
    auto& Race=Mode->Run;
    float W=Canvas->ClipX,H=Canvas->ClipY,S=FMath::Min(W/1280.f,H/720.f);
    if(S<=0) return;
    FLinearColor Panel(.008f,.018f,.044f,.91f),Amber(1,.68f,.08f),Cyan(.25f,1,.86f);
    auto Label=[&](const FString& Text,float X,float Y,float Scale,FLinearColor Color,bool Center=false)
    {
        float TextWidth=0,TextHeight=0;
        auto* Font=GEngine->GetLargeFont();
        GetTextSize(Text,TextWidth,TextHeight,Font,Scale*S);
        DrawText(Text,Color,X*S-(Center ? TextWidth*.5f : 0),Y*S,Font,Scale*S);
    };
    float Mid=W/(2*S);
    if(Race.won && Race.map.goalMode>=2){
        double seconds=Mode->FinishSeconds();
        if(seconds<2.1)return;
        // Project the inset onto the stopped board so it tracks the last
        // part of the zoom, including on ultrawide and narrow viewports.
        auto goal=Race.map.goal;
        FVector a=Project(At(goal.x-42,goal.z+84,-4));
        FVector b=Project(At(goal.x+42,goal.z+24,-4));
        float left=a.X,top=a.Y,width=b.X-a.X,height=b.Y-a.Y;
        if(width<=0 || height<=0)return;
        auto rect=[&](FLinearColor color,float y,float h){
            DrawRect(color,left,top+y*height,width,h*height);
        };
        auto text=[&](FString value,float u,float v,float size,FLinearColor color,float anchor=0.f){
            struct FBoardText : FCanvasTextItem {
                using FCanvasTextItem::FCanvasTextItem;
                using FCanvasTextItem::GetTextSize;
            };
            // Canvas needs a UFont-backed Slate font for cache selection.
            auto* face=Mode->BoardFont.Get();
            if(!face || face->FontCacheType!=EFontCacheType::Runtime){
                float tw=0,th=0;
                GetTextSize(value,tw,th,GEngine->GetLargeFont(),1.f);
                float scale=height*size/FMath::Max(1.f,th);
                DrawText(value,color,left+width*u-anchor*tw*scale,top+height*v,GEngine->GetLargeFont(),scale);
                return;
            }
            FSlateFontInfo font(face,FMath::Max(6,FMath::RoundToInt(height*size*.55f)),TEXT("Bold"));
            FBoardText item(FVector2D(left+width*u,top+height*v),FText::FromString(value),font,color);
            auto extent=item.GetTextSize(1.f);
            item.Position.X-=extent.X*anchor;
            item.Position.Y+=(size*height-extent.Y)*.5;
            Canvas->DrawItem(item);
        };
        auto clock=[](int frames){
            int cs=FMath::RoundToInt(frames*100./60.);
            return FString::Printf(TEXT("%02d:%02d.%02d"),cs/6000,cs/100%60,cs%100);
        };
        FLinearColor ink(.004,.012,.038),white(.96,.98,1);
        rect(ink,0,1);rect(FLinearColor(.01,.08,.19),0,.19);rect(Cyan,.186,.008);
        text(TEXT("STAGE CLEAR"),.5,.018,.14,Amber,.5);
        int timePoints=Gale::Run::timeBonus(Race.ticks);
        int base=Race.score-100*Race.rings-timePoints;
        int count=FMath::RoundToInt(Race.rings*FMath::SmoothStep(2.42,3.8,seconds));
        int bonus=FMath::RoundToInt(timePoints*FMath::SmoothStep(3.8,4.9,seconds));
        auto row=[&](FString title,FString value,float v){
            text(title,.055,v,.104,Cyan);
            text(value,.945,v,.104,white,1);
        };
        row(TEXT("TIME"),clock(Race.ticks),.221);
        row(TEXT("RINGS"),FString::Printf(TEXT("%d   +%d"),count,count*100),.353);
        row(TEXT("TIME BONUS"),FString::Printf(TEXT("+%d"),bonus),.485);
        rect(FLinearColor(.025,.107,.24),.631,.19);
        text(TEXT("SCORE"),.055,.648,.147,Amber);
        text(FString::Printf(TEXT("%06d"),base+count*100+bonus),.945,.648,.147,Amber,1);
        int delta=Race.ticks-Mode->PreviousBest;
        FString status=!Mode->RankedFinish?TEXT("UNRANKED RUN"):!Mode->PreviousBest?TEXT("FIRST FINISH"):
            !delta?TEXT("PERSONAL BEST MATCHED"):clock(FMath::Abs(delta))+
            (delta<0?TEXT(" FASTER  /  NEW BEST"):TEXT(" SLOWER THAN BEST"));
        text(status,.5,.862,.085,delta>0 && Mode->PreviousBest?Amber:Cyan,.5);
        if(seconds>=4.9){
            DrawRect(ink,W*.5f-229*S,H-48*S,458*S,34*S);
            text(TEXT("A   NEXT LEVEL      /      X   RANDOM      /      R   RETRY"),(W*.5f-left)/width,(H-43*S-top)/height,.068,white,.5);
        }
        return;
    }
    if(Race.map.profile.empty() || GetWorld()->GetTimeSeconds()<Mode->MessageUntil)
    {
        DrawRect(Panel,W*.5f-350*S,H-99*S,700*S,46*S);
        Label(Mode->Message,Mid,H/S-87,.85f,Cyan,true);
        if(Race.map.profile.empty()) return;
    }
    const FLinearColor White(.96f,.98f,1),Ink(.008f,.016f,.044f),Blue(.015f,.075f,.22f);
    float pulse=Race.rings?0.f:.5f+.5f*FMath::Cos(Race.ticks*.14f);
    FLinearColor ringPanel=FMath::Lerp(Blue,FLinearColor(.62f,.008f,.019f),pulse);
    auto rect=[&](float x,float y,float w,float h,FLinearColor color){
        DrawRect(color,x*S,y*S,w*S,h*S);
    };
    // Crisp numeric displays at any viewport scale.
    auto digits=[&](const FString& value,float left,float top,float size,FLinearColor tint){
        static const int masks[]={63,6,91,79,102,109,125,7,127,111};
        static const float segments[][4]={{1,0,14,3},{13,1,3,12},{13,14,3,12},{1,24,14,3},{0,14,3,12},{0,1,3,12},{1,12,14,3}};
        for(int i=0;i<value.Len();++i){
            if(value[i]==':'){
                for(float y:{7.f,17.f})rect(left,top+y*size,3*size,3*size,tint);
                left+=7*size;continue;
            }
            int digit=value[i]-'0';
            if(digit<0 || digit>9)continue;
            for(int j=0;j<7;++j)if(masks[digit]&(1<<j)){
                const auto& seg=segments[j];
                rect(left+seg[0]*size,top+seg[1]*size,seg[2]*size,seg[3]*size,tint);
            }
            left+=20*size;
        }
    };
    rect(24,22,288,68,Ink);
    rect(24,22,124,68,ringPanel);
    rect(24,22,124,4,Race.rings?Amber:White);
    rect(148,22,164,4,Cyan);
    Label(TEXT("RINGS"),86,28,1.08f,Race.rings?Amber:White,true);
    Label(TEXT("TIME"),230,28,1.08f,Cyan,true);
    digits(FString::Printf(TEXT("%03d"),Race.rings),Race.rings>999?41:53,49,1.15f,White);
    digits(FString::Printf(TEXT("%02d:%02d"),Race.ticks/3600,Race.ticks/60%60),182,49,1.15f,White);
    rect(24,90,234,30,Panel);
    Label(FString::Printf(TEXT("SCORE  %06d"),Race.score),36,95,1.05f,White);
    Label(FString::Printf(TEXT("LIVES  %d"),Race.lives),177,95,1.05f,Amber);
    rect(W/S-243,22,219,34,Panel);
    Label(FString::Printf(TEXT("%03d KM/H    %d/%d LOOPS"),
        int32(FMath::RoundToInt(std::hypot(Race.vx,Race.vz)*8.64)),Race.completed,int(Race.map.loops.size())),
        W/S-134,29,.97f,Cyan,true);
    DrawRect(Panel,W*.15f,H-28*S,W*.7f,5*S);
    DrawRect(Cyan,W*.15f,H-28*S,W*.7f*float(std::max(0.,Race.x/Race.map.finish)),5*S);
    for(auto L:Race.map.loops)
        DrawRect(Amber,W*(.15f+.7f*float(L.x/Race.map.finish))-2*S,H-32*S,4*S,13*S);
    if(Race.map.hill())
    {
        for(double seam:{Race.map.beacon,Race.map.second})
            DrawRect(Amber,W*(.15f+.7f*float(seam/Race.map.finish))-2*S,H-34*S,4*S,17*S);
        if(Race.map.workshop){
            rect(Mid-72,22,144,30,Panel);
            Label(FString::Printf(TEXT("LEVEL %d   /   U STUDIO"),FMath::Max(1,Mode->LevelNumber())),Mid,28,.94f,Amber,true);
        }
        else if(Race.map.jungle) Label(Race.x>=Race.map.second ? TEXT("ACT 2 / 2") : TEXT("ACT 1 / 2"),Mid,36,.94f,Amber,true);
        else Label(FString::Printf(TEXT("ACT %d / 3"),Race.x>=Race.map.second?3:Race.x>=Race.map.beacon?2:1),Mid,36,.94f,Amber,true);
        if(Race.arenaTime && Race.health)
            DrawRect(Amber,W*.4f,72*S,W*.2f*Race.health/(Race.mini()?6:8),6*S);
    }
    if(Race.won)
    {
        DrawRect(Panel,W*.5f-240*S,H*.5f-83*S,480*S,166*S);
        Label(TEXT("COAST CLEAR"),Mid,H/(2*S)-67,1.52f,Cyan,true);
        Label(FString::Printf(TEXT("%06d    /    %03d RINGS"),Race.score,Race.rings),Mid,H/(2*S)-8,.91f,Amber,true);
        Label(TEXT("A   NEXT LEVEL      X   RANDOM      R   RETRY"),Mid,H/(2*S)+36,.69f,FLinearColor::White,true);
    }
}
