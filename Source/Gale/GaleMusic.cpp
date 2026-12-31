#include "GaleMode.h"
#include "Components/AudioComponent.h"
#include "ProceduralMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "dr_libs_mp3decoder.h"

// Keep a short PCM queue for each audible or suspended track. The decoder
// and queue stay together so an interruption never seeks back to the intro.
namespace GaleAudio {
constexpr int StageTrack=0, BossTrack=13, PowerTrack=15, ClearTrack=16, LifeTrack=17;
struct Stream {
    TArray<uint8> Bytes;
    FMP3Decoder Decoder;
    int32 Offset=0, Rate=0, Channels=0;
    TWeakObjectPtr<UAudioComponent> Player;
    TWeakObjectPtr<USoundWaveProcedural> Wave;
    bool Eof=false;
    float Tail=0;

    bool Fill(bool Loop){
        auto* W=Wave.Get();
        if(!W)return false;
        int32 queued=W->GetAvailableAudioByteCount();
        if(Eof)return queued>0;
        if(Rate && queued>Rate*Channels/2)return true;
        float pcm[2304];
        int16 samples[2304];
        bool rewound=false;
        while(!Rate || queued<Rate*Channels){
            FMP3Decoder::FFrameInfo info{};
            int frames=Offset<Bytes.Num()?Decoder.Decode(&info,pcm,2304,Bytes.GetData()+Offset,Bytes.Num()-Offset):0;
            if(info.NumFrameBytes<=0 || info.NumFrameBytes>Bytes.Num()-Offset){
                if(!Loop || !Rate || rewound){Eof=true;break;}
                Decoder.Reset();Offset=0;rewound=true;continue;
            }
            Offset+=info.NumFrameBytes;
            if(frames<=0)continue;
            if(info.NumChannels<1 || info.NumChannels>2 || frames>1152 || info.SampleRate<8000 ||
                (Rate && (Rate!=info.SampleRate || Channels!=info.NumChannels))){Eof=true;break;}
            rewound=false;
            if(!Rate){
                Rate=info.SampleRate;Channels=info.NumChannels;
                W->SetSampleRate(Rate);W->NumChannels=Channels;
            }
            const int count=frames*Channels;
            for(int j=0;j<count;++j)samples[j]=int16(FMath::Clamp(pcm[j],-1.f,1.f)*32767.f);
            W->QueueAudio(reinterpret_cast<const uint8*>(samples),count*2);
            queued+=count*2;
        }
        return queued>0;
    }
    bool Start(UObject* Owner,const FString& File,bool Loop){
        if(!FFileHelper::LoadFileToArray(Bytes,*File))return false;
        auto* W=NewObject<USoundWaveProcedural>();
        Wave=W;
        W->Duration=INDEFINITELY_LOOPING_DURATION;
        W->bLooping=false;
        W->Priority=5.f;
        if(!Fill(Loop))return false;
        Player=UGameplayStatics::SpawnSound2D(Owner,W,.48f);
        UE_LOG(LogTemp,Display,TEXT("Gale music: %s (%d Hz, %d channels)"),*File,Rate,Channels);
        return Player.IsValid();
    }
    void Stop(){if(auto* A=Player.Get())A->Stop();}
};
}

struct FGaleMusic {
    TMap<int,FString> Files;
    TMap<int,TUniquePtr<GaleAudio::Stream>> Tracks;
    int Active=-1;
    bool GuardianSeen=false,Finished=false;
    int LivesQueued=0;
    void Drop(int Id){
        if(auto* S=Tracks.Find(Id)){(*S)->Stop();Tracks.Remove(Id);}
        if(Active==Id)Active=-1;
    }
    void Stop(){
        for(auto& Pair:Tracks)Pair.Value->Stop();
        Tracks.Empty();Active=-1;
    }
};

void AGaleMode::EndPlay(const EEndPlayReason::Type Reason){
    if(Music)Music->Stop();
    Music.Reset();
    Super::EndPlay(Reason);
}

void AGaleMode::StartMusic(){
    using namespace GaleAudio;
    if(Music)Music->Stop();
    Music.Reset();
    if(!GetWorld()->AllowAudioPlayback())return;
    Music=MakeShared<FGaleMusic>();
    const FString Root=FPaths::ProjectContentDir()/TEXT("Music");
    TArray<FString> Names;
    IFileManager::Get().FindFiles(Names,*(Root/TEXT("*.mp3")),true,false);
    Names.Sort();
    FString Default=Series.current=="peter-island"?TEXT("05"):Series.current=="angel-island" || Run.map.jungle?TEXT("08"):TEXT("04");
    for(const FString& Name:Names){
        FString Prefix=Name.Left(2);
        if(Name.Len()>2 && FChar::IsDigit(Name[2]))Prefix.Empty();
        int Id=FCString::Atoi(*Prefix);
        if(Id!=BossTrack && Id!=PowerTrack && Id!=LifeTrack && Id!=ClearTrack){
            if(MusicChoice.IsEmpty()?Prefix!=Default:!Name.Equals(MusicChoice,ESearchCase::IgnoreCase))continue;
            Id=StageTrack;
        }
        if(!Music->Files.Contains(Id))Music->Files.Add(Id,Root/Name);
    }
    if(!Music->Files.Contains(StageTrack) && MusicChoice!=TEXT("-"))
        UE_LOG(LogTemp,Warning,TEXT("Gale music: level track not found: %s"),*MusicChoice);
    UpdateMusic(0);
}

void AGaleMode::UpdateMusic(float Delta){
    using namespace GaleAudio;
    if(!Music || Music->Finished)return;
    auto& M=*Music;
    if(M.Active!=-1){
        auto& S=*M.Tracks.FindChecked(M.Active);
        if(auto* A=S.Player.Get())A->SetPaused(Frozen);
        if(Frozen)return;
        if(!S.Player.IsValid() || (!S.Fill(M.Active!=LifeTrack && M.Active!=ClearTrack) && (S.Tail+=Delta)>.10f)){
            int Old=M.Active;
            M.Drop(Old);
            if(Old==ClearTrack){M.Finished=true;UE_LOG(LogTemp,Display,TEXT("Gale music: silent after act clear"));return;}
            if(Old==LifeTrack)--M.LivesQueued;
            else M.Files.Remove(Old);
        }
    }
    if(Frozen)return;
    if(Run.won){
        if(M.Active==ClearTrack)return;
        M.Stop();
    }else{
        if(StudioBoss && !M.GuardianSeen && !Run.guardianFall){
            auto* PC=GetWorld()->GetFirstPlayerController();
            FVector2D Screen;
            int32 W=0,H=0;
            PC->GetViewportSize(W,H);
            M.GuardianSeen=PC->ProjectWorldLocationToScreen(StudioBoss->GetComponentLocation(),Screen)
                && Screen.X>=0 && Screen.X<W && Screen.Y>=0 && Screen.Y<H;
        }
        if(!Run.invincible)M.Drop(PowerTrack);
        if(!((M.GuardianSeen && !Run.guardianFall) || (Run.arenaTime && Run.health>0) || Run.raid()))M.Drop(BossTrack);
    }
    const bool Fighting=(M.GuardianSeen && !Run.guardianFall) || (Run.arenaTime && Run.health>0) || Run.raid();
    for(const int Id:{ClearTrack,LifeTrack,PowerTrack,BossTrack,StageTrack}){
        if((Run.won && Id!=ClearTrack) || (!Run.won && Id==ClearTrack) || (Id==LifeTrack && !M.LivesQueued)
            || (Id==PowerTrack && !Run.invincible) || (Id==BossTrack && !Fighting) || !M.Files.Contains(Id))continue;
        if(M.Active==Id)return;
        if(M.Active!=-1){
            auto& Current=*M.Tracks.FindChecked(M.Active);
            if(auto* A=Current.Player.Get())A->SetPaused(true);
            M.Active=-1;
        }
        if(auto* Existing=M.Tracks.Find(Id)){
            if(auto* A=(*Existing)->Player.Get()){
                A->SetPaused(false);M.Active=Id;
                UE_LOG(LogTemp,Display,TEXT("Gale music resumed: %s"),*M.Files[Id]);
                return;
            }
            M.Drop(Id);
        }
        auto Next=MakeUnique<Stream>();
        if(Next->Start(this,M.Files[Id],Id!=LifeTrack && Id!=ClearTrack)){
            M.Tracks.Add(Id,MoveTemp(Next));M.Active=Id;return;
        }
        UE_LOG(LogTemp,Warning,TEXT("Gale music: cannot play %s"),*M.Files[Id]);
        M.Files.Remove(Id);
    }
    if(Run.won)M.Finished=true;
}

void AGaleMode::MusicLife(){
    if(Music)++Music->LivesQueued;
}
