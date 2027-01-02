#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Run.h"
#include "Series.h"
#include "GaleMode.generated.h"

class ACameraActor;
class UProceduralMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UInstancedStaticMeshComponent;
namespace Gale::Art { struct Mesh; struct Garden; }

struct FGaleMote
{
    FVector Start,Velocity;
    int32 Birth,Duration,Style;
};

UCLASS()
class AGaleMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AGaleMode();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float Seconds) override;
    Gale::Run Run;
    bool Frozen=false;
    int32 LevelNumber() const {return Series.index(Series.current)+1;}
    double FinishSeconds() const { return AfterGoal; }
    int32 PreviousBest=0;
    UPROPERTY() TObjectPtr<class UFont> BoardFont;
    FString RecordPath;
    bool RankedFinish=false;
    FString Message;
    double MessageUntil=0;
private:
    UPROPERTY() TObjectPtr<ACameraActor> Camera;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<class USkyLightComponent> Fill;
    UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Mist;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Squall;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Clouds;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> SpikeParts;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Magma;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> ForgeParts;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MeadowSky;
    TSharedPtr<class FMeadowViewExtension,ESPMode::ThreadSafe> MeadowView;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> MeadowBackdrop;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> MeadowLand;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Bolt;
    bool Flashes=true;
    int32 Climate=0;
    void ConfigureWeather();
    void UpdateWeather(double Time,const FVector& View);
    UPROPERTY() TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Tide;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PalmBark;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PalmLeaves;
    UPROPERTY() TObjectPtr<AActor> Stage;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Particles;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> RingPool;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Guards;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> GuardParts;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Fans;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Reeds;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> RunnerParts;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Planks;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Features;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Pool;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> SpringHeads;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> StudioPole;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> FinishBoard;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> FinishSmile;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> CheckLights;
    double FinishSpeed=0,FinishX=0,FinishZ=0;
    int FinishDir=1;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> StudioBoss;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Props;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Bullets;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Nuts;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Boss;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Lantern;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> LampCore;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Pilot;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PowerFilm;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> PowerQuad;
    UPROPERTY() TObjectPtr<class UPointLightComponent> StarLight;
    void BuildPower();
    void PresentPower(FVector Center,double Time);
    void BuildHill();
    void PresentHill(FVector Feet,double Pitch,double Time,bool Show);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Wheel;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Shell;
    TArray<FGaleMote> Motes;
    TArray<FTransform> Transforms[3];
    FVector Previous=FVector::ZeroVector;
    FRandomStream Dice{503};
    double Debt=0,PreviousAngle=0,PreviousSpin=0,AfterGoal=0;
    bool Pending=false,Ready=false,Balanced=false;
    int32 Active=0;
    UProceduralMeshComponent* BuildShip();
    UProceduralMeshComponent* Model(const Gale::Art::Mesh& Geometry,bool Water=false,UMaterialInterface* Terrain=nullptr,bool Horizontal=false);
    void DressCoast(const Gale::Art::Garden& Vista);
    void Notice(const FString& Text);
    Gale::Series Series;
    bool ReadSeries();
    void LoadTrack(int32 Slot,int32 Level=-1);
    void ResetView();
    TSharedPtr<struct FGaleMusic> Music;
    FString MusicChoice;
    void StartMusic();
    void UpdateMusic(float Delta);
    void MusicLife();
    void BuildCoast();
    void Present(float Seconds);
    void Emit();
    void ShowMotes(double Time);
};

UCLASS()
class AGaleHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
