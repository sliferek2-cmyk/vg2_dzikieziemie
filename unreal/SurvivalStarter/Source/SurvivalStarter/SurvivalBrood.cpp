#include "SurvivalBrood.h"
#include "Misc/Paths.h"
#include "SurvivalPatrol100.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalForgeView.h"
#include "SurvivalArrowAnchor.h"
#include "SurvivalArmourFinish.h"
#include "SurvivalCharacter.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundWaveProcedural.h"
#include "SurvivalOrcFaces.h"
#include "SurvivalNightMesh.h"
#include "SurvivalSentinelMesh.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"
#include "UObject/UObjectGlobals.h"

/** Keep collision independent of animated legs, horns, hair and claws. */
ASurvivalBrood::ASurvivalBrood()
{
    GetCapsuleComponent()->InitCapsuleSize(55.f,61.f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    GetCharacterMovement()->bRunPhysicsWithNoController=true;
    BodySurface=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Bestiary"));
    BodySurface->SetupAttachment(GetCapsuleComponent());
    BodySurface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BodySurface->SetCanEverAffectNavigation(false);
}

/** Match the selected encounter to the shipped model. */
const TCHAR* ASurvivalBrood::Title(int32 EntryId)
{
    static const TCHAR* Names[]={
#define DZ_NIGHT(N,R,S) TEXT(N),
#include "SurvivalNightList.inl"
#undef DZ_NIGHT
    };
    if(EntryId>=4 && EntryId<DzNight::Count)return Names[EntryId-4];
    const auto Form=DzNight::rig(EntryId);
    switch(Form){
    case DzCombat::Species::Hound:return TEXT("Wilkołak");
    case DzCombat::Species::Warden:return TEXT("Rogaty demon");
    case DzCombat::Species::Wraith:return TEXT("Widmo");
    default:return TEXT("Pająk");
    }
}

/** Announce the locked attack before damage is evaluated. */
const TCHAR* ASurvivalBrood::Warning() const
{
    if(Sentinel.recovery.counter)return Brain.high?TEXT("KONTRA • WYSOKO"):TEXT("KONTRA • NISKO");
    if(Sentinel.assault.shield)return TEXT("TARCZA • POWALENIE");
    if(Sentinel.rank>=0)return Brain.high?TEXT("MIECZ • WYSOKO"):TEXT("MIECZ • NISKO");
    static const TCHAR* Warnings[]={TEXT("JAD!"),TEXT("UKĄSZENIE!"),TEXT("PANCERZ!"),TEXT("SZAŁ!"),TEXT("DRENAŻ!"),
        TEXT("ODRZUT!"),TEXT("ODROST!"),TEXT("DWUCIOS!"),TEXT("OSŁONA!"),TEXT("POWRÓT!")};
    if(Brain.Id==DzSickle::Id)return Brain.leadLeft()?TEXT("LEWY PAZUR!"):TEXT("PRAWY PAZUR!");
    if(Brain.Id>=4)return Brain.Combo?TEXT("DRUGI CIOS!"):Warnings[int(Brain.Ability)];
    switch(Brain.Form){
    case DzCombat::Species::Hound:return TEXT("PAZURY!");
    case DzCombat::Species::Warden:return TEXT("ZMIAŻDŻENIE!");
    case DzCombat::Species::Wraith:return TEXT("WYSSANIE!");
    default:return TEXT("Ugryzienie!");
    }
}

/** Give each member an identifiable tabard and name. */
const TCHAR* ASurvivalBrood::EncounterName()const
{
    static const TCHAR* Names[]={TEXT("Strażnik • Lazur"),TEXT("Strażnik • Ametyst"),TEXT("Strażnik • Bursztyn"),TEXT("Gracz")};
    static const TCHAR* Clans[]={TEXT("Ork • Lazur"),TEXT("Ork • Ametyst"),TEXT("Ork • Bursztyn")};
    if(Sentinel.orc && Sentinel.rank>=0 && Sentinel.rank<3)return Clans[Sentinel.rank];
    if(PatrolModel!=INDEX_NONE)return DzPatrol::Models[PatrolModel].Name;
    return Sentinel.rank>=0?Names[Sentinel.rank]:Title(Brain.Id);
}

/** Match the collider to the upright mesh and reuse the arena vertex-colour material. */
bool ASurvivalBrood::ConfigureSentinel(int32 Rank)
{
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SurvivalArt/TreeWind/M_Brood.M_Brood"));
    // The basic UE art import supplies a two-sided vertex-colour material even without the tree pack.
    if(!Surface)Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SurvivalArt/Materials/M_AvatarV1.M_AvatarV1"));
    if(!Surface || Rank<0 || Rank>=4)return false;
    Sentinel.equip(Rank,Brain);
    if(Rank<3 && FParse::Param(FCommandLine::Get(),TEXT("DZOrcs"))){
        auto* Trial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SurvivalArt/Materials/M_OrcAsh.M_OrcAsh"));
        if(Trial){
            Surface=Trial;Sentinel.orc=true;
            TArray<uint8> BustData;
            auto* IronSurface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SurvivalArt/Materials/M_IronOrcV2.M_IronOrcV2"));
            const FString BustPath=FPaths::ProjectContentDir()/TEXT("IronOrc.dzb");
            if(IronSurface && FFileHelper::LoadFileToArray(BustData,*BustPath) &&
                IronModel.load(BustData.GetData(),BustData.Num())){
                Sentinel.ironBust=true;
                Garments.separate(IronModel);
                Armour.equip(Rank);
                BodySurface->SetMaterial(1,IronSurface);
                auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SurvivalArt/Materials/M_AvatarV1.M_AvatarV1"));
                for(int32 Section=2;Section<=4;++Section)BodySurface->SetMaterial(Section,Finish?Finish:Surface);
            }
            UE_LOG(LogTemp,Display,TEXT("OrcTrial applied rank=%d"),Rank);
        }
    }
    GetCapsuleComponent()->SetCapsuleSize(40.f,92.f);
    BodySurface->SetRelativeLocation(FVector(0,0,-92));
    BodySurface->SetMaterial(0,Surface);
    RenderSentinel(true);
    return true;
}

/** Queue mono PCM on a dedicated actor component and stop it at the end of the phrase. */
static void PlayOrcBuffer(ASurvivalBrood* Host,UProceduralMeshComponent* Root,TObjectPtr<UAudioComponent>& Speaker,
                          double& StopTime,const std::vector<int16_t>& PCM,float Height)
{
    if(!Speaker){
        Speaker=NewObject<UAudioComponent>(Host);
        Speaker->bAutoActivate=false;
        Speaker->SetupAttachment(Root);
        Speaker->RegisterComponent();
    }
    Speaker->Stop();
    Speaker->SetRelativeLocation(FVector(0,0,Height));
    USoundWaveProcedural* Wave=NewObject<USoundWaveProcedural>(Host);
    Wave->SetSampleRate(DzVoice::Rate);
    Wave->NumChannels=1;
    Wave->Duration=float(PCM.size())/DzVoice::Rate;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.data()),int32(PCM.size()*sizeof(int16)));
    Speaker->SetSound(Wave);
    Speaker->SetVolumeMultiplier(.82f);
    Speaker->Play();
    StopTime=Host->GetWorld()->GetTimeSeconds()+Wave->Duration;
}

/** An impact can overlap a cry from the same fighter. */
void ASurvivalBrood::StrikeSound(int32 MaterialIndex,bool Broken)
{
    PlayOrcBuffer(this,BodySurface,PlateSpeaker,PlateStop,DzVoice::impact(MaterialIndex,Broken),122);
}

/** Play one mono source per actor. Replacement stops the interrupted roar immediately. */
void ASurvivalBrood::SpeakOrc()
{
    const auto Cue=Performance.cue;
    if(Cue==DzVoice::Call::Silent || GetNetMode()==NM_DedicatedServer)return;
    const auto PCM=DzVoice::speak(Cue,Sentinel.rank,++VoiceSequence+uint32(Sentinel.rank)*103u,
        Cue==DzVoice::Call::Pain?Performance.strength:1.f);
    if(PCM.empty())return;
    PlayOrcBuffer(this,BodySurface,OrcSpeaker,VoiceStop,PCM,158);
    if(FParse::Param(FCommandLine::Get(),TEXT("DZValleyBattle"))){
        auto* PC=GetWorld()->GetFirstPlayerController();
        if(auto* Hero=PC?Cast<ASurvivalCharacter>(PC->GetPawn()):nullptr)
            Hero->RecordOrcVoice(Sentinel.rank,Cue,PCM);
    }
}

/** Section one shares the same physical pose as the gloves, sword and shield in section zero. */
void ASurvivalBrood::RenderIron(bool Initial,const DzSentinel::Frames* Physical)
{
    TArray<FVector> P,N;
    TArray<FProcMeshTangent> T;
    TArray<FVector2D> UV;
    TArray<FColor> Tint;
    std::vector<DzRag::V> Pigment;
    if(Initial){
        Pigment=DzIron::sculpt(IronModel,Sentinel.rank);
        FaceShapes=DzIron::prepareFace(IronModel,Sentinel.rank);
    }
    const double Now=GetWorld()->GetTimeSeconds();
    const float StepSeconds=FaceTime<0?0.f:float(FMath::Max(0.,Now-FaceTime));
    FaceTime=Now;
    Performance.step(StepSeconds,Dying?0.f:Brain.Health,Brain.Telegraph || Sentinel.assault.execution>0,
                     Physical!=nullptr,Sentinel.rank);
    SpeakOrc();
    const auto& Acting=Performance.face;
    if(FParse::Param(FCommandLine::Get(),TEXT("DZFaceReview")) && StepSeconds>0 &&
       (Acting.pain>0 || Acting.roar>0 || Acting.anger>0)){
        UE_LOG(LogTemp,Display,TEXT("OrcFace rank=%d hurt=%.3f threat=%.3f roar=%.3f jaw=%.3f"),
            Sentinel.rank,Acting.pain,Acting.anger,Acting.roar,Acting.jaw);
    }
    const int32 Count=int32(IronModel.samples.size());
    P.Reserve(Count);N.Reserve(Count);T.Reserve(Count);
    if(Initial){UV.Reserve(Count);Tint.Reserve(Count);}
    size_t Cursor=0;
    for(size_t Index=0;Index<IronModel.samples.size();++Index){
        auto Bind=IronModel.samples[Index];
        if(Cursor<FaceShapes.size() && FaceShapes[Cursor].index==Index)
            Bind=DzIron::perform(Bind,FaceShapes[Cursor++],Acting);
        const auto A=DzIron::place(Bind,SentinelPose,Physical);
        P.Emplace(A.p.X,A.p.Y,A.p.Z);
        N.Emplace(A.n.X,A.n.Y,A.n.Z);
        T.Emplace(FVector(A.t.X,A.t.Y,A.t.Z),A.sign<0);
        if(Initial){
            UV.Emplace(A.u,A.v);
            const auto Shade=Pigment[Tint.Num()];
            Tint.Emplace(uint8(Shade.X),uint8(Shade.Y),uint8(Shade.Z),uint8(255));
        }
    }
    if(Initial){
        TArray<int32> Faces;
        Faces.Append(IronModel.faces.data(),int32(IronModel.faces.size()));
        BodySurface->CreateMeshSection(1,P,Faces,N,UV,Tint,T,false);
        UE_LOG(LogTemp,Display,TEXT("SculptOrc active rank=%d vertices=%d"),Sentinel.rank,Count);
    }else BodySurface->UpdateMeshSection(1,P,N,UV,Tint,T);
}

/** Rebuild the draw section only on an equipment change. Keep the underlying tunic intact. */
void ASurvivalBrood::RenderPlate(int32 Piece,const DzSentinel::Frames* Physical)
{
    const int32 Section=2+Piece;
    if(!DzKit::Sections::visible(Armour.worn,Piece)){
        if(DzKit::Sections::visible(DrawnGear,Piece))BodySurface->ClearMeshSection(Section);
        return;
    }

    const bool Rebuild=DrawnGear!=Armour.worn;
    auto& Part=Garments.parts[Piece];
    auto* Finish=Rebuild?ResolveDZFinish(Armour.worn):nullptr;
    std::vector<DzRag::V> Palette;
    if(Rebuild){
        BodySurface->SetMaterial(Section,Finish?Finish:BodySurface->GetMaterial(0));
        auto Cut=DzCuts::make(Armour.worn,Piece);
        Part=std::move(Cut.mesh);
        Palette=std::move(Cut.dye);
    }
    TArray<FVector> P,N;
    TArray<FProcMeshTangent> T;
    TArray<FVector2D> UV;
    TArray<FColor> Tint;
    const int32 Count=int32(Part.samples.size());
    P.Reserve(Count);N.Reserve(Count);T.Reserve(Count);
    for(const auto& Bind:Part.samples){
        const auto A=DzIron::place(Bind,SentinelPose,Physical);
        P.Emplace(A.p.X,A.p.Y,A.p.Z);
        N.Emplace(A.n.X,A.n.Y,A.n.Z);
        T.Emplace(FVector(A.t.X,A.t.Y,A.t.Z),A.sign<0);
        if(Rebuild){
            UV.Emplace(A.u,A.v);
            const auto RGB=Finish?DzCuts::modulation(Palette[Tint.Num()]):Palette[Tint.Num()];
            Tint.Emplace(uint8(RGB.X),uint8(RGB.Y),uint8(RGB.Z),255);
        }
    }
    if(Rebuild){
        TArray<int32> Faces;
        Faces.Append(Part.faces.data(),int32(Part.faces.size()));
        BodySurface->CreateMeshSection(Section,P,Faces,N,UV,Tint,T,false);
    }else BodySurface->UpdateMeshSection(Section,P,N,UV,Tint,T);
}

/** Preserve topology and upload the new joint positions at the normal pose frequency. */
void ASurvivalBrood::RenderSentinel(bool Initial)
{
    const bool Physical=Dying || Prone.remaining>0;
    DzSentinel::Frames Frames{};
    if(Physical)Frames=DzSentinel::frames(Doll);
    else DzSentinel::build(Model,Sentinel,Brain,float(GetVelocity().Size2D()),SentinelPose,Wounds.side);
    if(Sentinel.ironBust){
        RenderIron(Initial,Physical?&Frames:nullptr);
        for(int32 Piece=0;Piece<3;Piece++)RenderPlate(Piece,Physical?&Frames:nullptr);
        if(DrawnGear!=Armour.worn){
            UE_LOG(LogTemp,Display,TEXT("OrcKit render rank=%d item=%d sections=%d"),
                Sentinel.rank,int(Armour.worn),SurvivalInventory::Plates(Armour.worn));
            DrawnGear=Armour.worn;
        }
    }
    const int32 Count=int32(Model.Vertices.size());
    if(Initial){
        Positions.SetNum(Count);Normals.SetNum(Count);
        for(const auto& V:Model.Vertices){
            Colors.Emplace(V.Color[0],V.Color[1],V.Color[2],255);
            const auto UV=DzSentinel::orcUV(V);
            Channels.Emplace(UV[0],UV[1]);
        }
    }
    for(int32 I=0;I<Count;++I){
        const auto& V=Model.Vertices[I];
        DzRag::V P{V.Position[0],V.Position[1],V.Position[2]},N{V.Normal[0],V.Normal[1],V.Normal[2]};
        if(Sentinel.ironBust && V.Joint[0]==DzSentinel::Helmet && V.Joint[1]){
            using namespace DzRag;
            const auto Origin=SentinelPose[DzSentinel::Chest]-DzRag::V{0,0,45};
            P=P-Origin;
            DzIron::feature(P,N,V.Joint[1],Performance.face);
            P=P+Origin;
            if(Physical){
                const auto& HeadFrame=Frames[DzSentinel::Helmet];
                P=Apply(HeadFrame,P);N=Apply(HeadFrame,N)-Apply(HeadFrame,{});
            }
        }else if(Physical)DzSentinel::skinVertex(V,Frames,P,N);
        Positions[I]=FVector(P.X,P.Y,P.Z);
        Normals[I]=FVector(N.X,N.Y,N.Z);
    }
    if(Initial){
        TArray<int32> Faces;Faces.Append(Model.Indices.data(),int32(Model.Indices.size()));
        BodySurface->CreateMeshSection(0,Positions,Faces,Normals,Channels,Colors,TArray<FProcMeshTangent>(),false);
    }else BodySurface->UpdateMeshSection(0,Positions,Normals,Channels,Colors,TArray<FProcMeshTangent>());
    if(Initial)ClearPins();else UpdatePins();
}

// The collision capsule identifies the target. An animated triangle determines the wound.
ASurvivalBrood::FShotSurface ASurvivalBrood::LocateArrow(FVector Contact,FVector Flight) const{
    FShotSurface Shot;
    if(Dying || Positions.IsEmpty())return Shot;
    const auto& Space=BodySurface->GetComponentTransform();
    const auto Origin=Space.InverseTransformPosition(Contact);
    const auto Axis=Space.InverseTransformVectorNoScale(Flight).GetSafeNormal();
    auto Vec=[](FVector V){return DzForge::V{V.X,V.Y,V.Z};};
    DzArrow::Anchor Hit;
    for(size_t I=0;I+2<Model.Indices.size();I+=3){
        const int32 A=Model.Indices[I],B=Model.Indices[I+1],C=Model.Indices[I+2];
        Hit.test(A,B,C,Vec(Positions[A]),Vec(Positions[B]),Vec(Positions[C]),Vec(Origin),Vec(Axis));
    }
    if(Hit.a<0)return Shot;
    Shot.Triangle=FIntVector(Hit.a,Hit.b,Hit.c);
    Shot.Weights=FVector(1.-Hit.u-Hit.v,Hit.u,Hit.v);
    Shot.Direction=Axis;
    // Keep grazing capsule contacts at base damage without a special effect.
    if(Hit.depth==1e9)return Shot;
    if(Sentinel.rank<0){
        Shot.Zone=DzWound::skin(Brain.Form,Model.Vertices[Hit.a],Model.Vertices[Hit.b],Model.Vertices[Hit.c],Hit.u,Hit.v);
    }else{
        const int32 Piece=Model.Vertices[Hit.a].Joint[0];
        if(Piece==DzSentinel::Helmet)Shot.Zone=DzWound::Zone::Head;
        if(Piece>=DzSentinel::LeftThigh && Piece<=DzSentinel::LeftBoot)Shot.Zone=DzWound::Zone::LeftLeg;
        if(Piece>=DzSentinel::RightThigh && Piece<=DzSentinel::RightBoot)Shot.Zone=DzWound::Zone::RightLeg;
        if(Piece>=DzSentinel::LeftArm && Piece<=DzSentinel::RightSleeve)Shot.Zone=DzWound::Zone::Arm;
    }
    return Shot;
}
void ASurvivalBrood::EmbedArrow(const FShotSurface& Shot,SurvivalInventory::Item Bow){
    if(Recovery.sorted || Shot.Triangle.X<0 || !SurvivalInventory::IsBow(Bow))return;
    const bool Local=SurvivalInventory::LocalBow(Bow);
    UMeshComponent* Shaft=nullptr;
    if(Local){
        auto* Regional=NewObject<UProceduralMeshComponent>(this);
        DzForge::Archery(*Regional,0,SurvivalInventory::BowRank(Bow),DzForge::ArchPart::Shaft);
        Shaft=Regional;
    }else{
        auto* Standard=NewObject<UStaticMeshComponent>(this);
        Standard->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SurvivalArt/EquipmentLibrary/Lesnik/SM_Arrow_F4.SM_Arrow_F4")));
        Shaft=Standard;
    }
    Shaft->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shaft->SetCanEverAffectNavigation(false);
    Shaft->SetupAttachment(BodySurface);
    Shaft->RegisterComponent();
    FArrowPin Pin;
    Pin.Shaft=Shaft;
    Pin.Vertices=Shot.Triangle;
    Pin.Weights=Shot.Weights;
    Pin.Direction=Shot.Direction;
    const auto& Tri=Shot.Triangle;
    Pin.Normal=FVector::CrossProduct(Positions[Tri.Y]-Positions[Tri.X],Positions[Tri.Z]-Positions[Tri.X]).GetSafeNormal();
    Pin.Tail=Local?68.:26.;
    Embedded.Add(Pin);
    UpdatePins();
}
void ASurvivalBrood::UpdatePins(){
    for(const auto& Pin:Embedded){
        if(!Pin.Shaft.IsValid())continue;
        const auto& A=Positions[Pin.Vertices.X];
        const auto& B=Positions[Pin.Vertices.Y];
        const auto& C=Positions[Pin.Vertices.Z];
        const auto Point=A*Pin.Weights.X+B*Pin.Weights.Y+C*Pin.Weights.Z;
        const auto Normal=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        const auto Along=Normal.IsNearlyZero()?Pin.Direction:FQuat::FindBetweenNormals(Pin.Normal,Normal).RotateVector(Pin.Direction);
        Pin.Shaft->SetRelativeLocationAndRotation(Point-Along*Pin.Tail,Along.Rotation());
    }
}
DzRecovery::Result ASurvivalBrood::RecoverArrows(USurvivalInventoryComponent& Pack){
    if(!Dying || Embedded.IsEmpty())return {};
    const auto Result=Recovery.collect(Embedded.Num(),[](){return FMath::RandRange(0,99);},
        [&Pack](int Count){return Pack.AddItem(ESurvivalItem::Branch,Count);});
    for(int I=0;I<Result.saved+Result.broken;++I){
        auto Pin=Embedded.Pop();
        if(Pin.Shaft.IsValid())Pin.Shaft->DestroyComponent();
    }
    if(Embedded.IsEmpty())SetLifeSpan(4.f);
    return Result;
}
void ASurvivalBrood::ClearPins(){
    for(auto& Pin:Embedded)if(Pin.Shaft.IsValid())Pin.Shaft->DestroyComponent();
    Embedded.Reset();
}

/** Load only the selected skin. Missing content aborts instead of showing an invisible target. */
FBox ASurvivalBrood::PatrolBounds() const { return BodySurface->Bounds.GetBox(); }
bool ASurvivalBrood::Configure(int32 EntryId,int32 Variant)
{
    const auto Form=DzNight::rig(EntryId);
    static const TCHAR* Assets[]={TEXT("tarantula"),TEXT("werewolf"),TEXT("horned-demon"),TEXT("antler-wraith")};
    const int32 Index=int32(Form);
    if(Index<0 || Index>=int32(DzCombat::Species::Count)) return false;
    TArray<uint8> Bytes;
    if(Variant < -1 || Variant>=100)return false;
    PatrolModel=Variant;
    const auto* Info=Variant>=0?&DzPatrol::Models[Variant]:nullptr;
    const FString ModelName=Info?FString::Printf(TEXT("Bestiary100/B%02d_%02d"),Variant/10+1,Variant%10+1):FString(Assets[Index]);
    const FString Path=FPaths::ProjectContentDir()/(ModelName+TEXT(".dzb"));
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SurvivalArt/TreeWind/M_Brood.M_Brood"));
    if(!Surface || !FFileHelper::LoadFileToArray(Bytes,*Path) || !Model.Load(Bytes.GetData(),Bytes.Num())){
        UE_LOG(LogTemp,Error,TEXT("Bestiary unavailable: %s"),*ModelName);
        return false;
    }
    constexpr int32 RigSizes[]={35,49,49,43};
    if(int32(Model.Bones)!=(Info?Info->Bones:RigSizes[Index])) return false;
    if(!Info && !DzNight::sculpt(Model,EntryId))return false;
    Brain.select(EntryId);
    Wounds={};
    GetCharacterMovement()->MaxWalkSpeed=Brain.profile().Speed;
    constexpr float Halves[]={48,89,116,102};
    constexpr float Radii[]={48,43,54,39};
    const float Half=Info?Info->Half:Halves[Index];
    const float Factor=Info?1.f:DzNight::sizeOf(EntryId);
    AddActorWorldOffset(FVector(0,0,Half*Factor-61.f));
    SetActorScale3D(FVector(Factor));
    GetCapsuleComponent()->SetCapsuleSize(Info?Info->Radius:Radii[Index],Half);
    // Keep a long snout outside the camera at melee range. Anchor the capsule near the forequarters.
    float Front=0.f;
    if(Info)for(const auto& V:Model.Vertices)Front=FMath::Max(Front,V.Position[0]);
    const float Shift=Info?FMath::Max(0.f,Front-Info->Radius-12.f):0.f;
    BodySurface->SetRelativeLocation(FVector(-Shift,0,-Half));
    BodySurface->SetMaterial(0,Surface);
    const int32 Count=int32(Model.Vertices.size());
    Positions.SetNumUninitialized(Count);Normals.SetNumUninitialized(Count);
    Colors.Reserve(Count);Channels.Reserve(Count);
    for(const auto& V:Model.Vertices){
        Colors.Emplace(V.Color[0],V.Color[1],V.Color[2],255);
        Channels.Emplace(V.Color[3]/255.,0.);
    }
    RenderPose(0,0,true);
    UE_LOG(LogTemp,Display,TEXT("DuelQA model=%s vertices=%d bones=%d"),*ModelName,Count,int32(Model.Bones));
    return true;
}

/** Deform rest coordinates and normals from the per-joint animation, preserving mesh topology. */
void ASurvivalBrood::RenderPose(int32 Clip,float Phase,bool Initial)
{
    DzBestiary::Matrix Palette[128];
    if(PatrolModel!=INDEX_NONE){
        if(Dying || Prone.remaining>0){
            Model.Sample(3,Dying?FMath::Clamp(DeathTime/Model.Clips[3].Duration,0.f,1.f):Prone.weight(),Palette);
        }else{
            Model.Sample(Clip,FMath::Clamp(Phase,0.f,1.f),Palette);
            if(Clip==0 && PatrolMotion>0.001f){
                DzBestiary::Matrix Walk[128];
                Model.Sample(1,PatrolStep,Walk);
                for(uint32 J=0;J<Model.Bones;J++)for(int K=0;K<12;K++)
                    Palette[J].M[K]=FMath::Lerp(Palette[J].M[K],Walk[J].M[K],PatrolMotion);
            }
        }
    }else if(Dying || Prone.remaining>0){
        FMemory::Memcpy(Palette,LastLivePose,sizeof(Palette));
        Doll.skin(LastLivePose,Palette);
        if(!Dying && Prone.weight()<1.f){
            DzBestiary::Matrix Idle[128]{};
            Model.Sample(0,0,Idle);
            for(int32 I=0;I<int32(Model.Bones);++I)
                for(int32 J=0;J<12;++J)
                    Palette[I].M[J]=FMath::Lerp(Idle[I].M[J],Palette[I].M[J],Prone.weight());
        }
    }
    else {
        Model.Sample(Clip,Phase,Palette);
        DzLocomotion::animate(Palette,Brain.Id,Gait,SickleDrive,Clip==2,
            [this](DzRag::V P){return FloorAt(P);});
        DzLocomotion::strike(Palette,Brain,Clip==2?Phase:0,SickleDrive);
        FMemory::Memcpy(LastLivePose,Palette,Model.Bones*sizeof(Palette[0]));
    }
    for(int32 I=0;I<Positions.Num();++I){
        float P[3]={},N[3]={};
        DzBestiary::Skin(Model.Vertices[I],Palette,P,N);
        Positions[I]=FVector(P[0],P[1],P[2]);
        Normals[I]=FVector(N[0],N[1],N[2]).GetSafeNormal();
    }
    if(PatrolModel>=0){
        double Bottom=10000.;
        for(const auto& P:Positions) Bottom=FMath::Min(Bottom,P.Z);
        for(auto& P:Positions)P.Z-=Bottom;
    }
    if(Initial){
        TArray<int32> Faces;
        Faces.Append(Model.Indices.data(),int32(Model.Indices.size()));
        BodySurface->CreateMeshSection(0,Positions,Faces,Normals,Channels,Colors,TArray<FProcMeshTangent>(),false);
    }else BodySurface->UpdateMeshSection(0,Positions,Normals,Channels,Colors,TArray<FProcMeshTangent>());
    if(Initial)ClearPins();else UpdatePins();
}

/** Sync maximum reach to the hit frame. The tarantula has a separate threat display. */
void ASurvivalBrood::PoseLegs(float Dt,float WildlifeSpeed)
{
    Pulse+=Dt;
    Gait.limp=Wounds.side;
    if(Sentinel.rank>=0){
        Elapsed+=Dt;
        if(Elapsed>=1.f/30.f){Elapsed=0;RenderSentinel();}
        return;
    }
    SickleDrive.advance(Brain,Dt);
    const auto P=Brain.profile();
    const float Impact=PatrolModel>=0?.5f:(Brain.Form==DzCombat::Species::Spider?.79f:.57f);
    const float Speed=WildlifeSpeed>=0?WildlifeSpeed:float(GetVelocity().Size2D());
    {
        const float Factor=DzNight::sizeOf(Brain.Id);
        const FVector Local=GetActorRotation().UnrotateVector(GetVelocity());
        DzLocomotion::advance(Gait,Brain.Form,Dt,Speed/Factor,float(Local.Y)/Factor,float(Local.Z),GetCharacterMovement()->IsFalling());
        DodgeTime=FMath::Max(0.f,DodgeTime-Dt);
        LeapCooldown=FMath::Max(0.f,LeapCooldown-Dt);
    }
    if(PatrolModel>=0){
        PatrolMotion=FMath::FInterpTo(PatrolMotion,FMath::Clamp(Speed/85.f,0.f,1.f),Dt,10.f);
        PatrolStep=FMath::Fmod(PatrolStep+Dt*FMath::Clamp(Speed/155.f,.45f,2.1f)/Model.Clips[1].Duration,1.f);
    }
    if(WasWarning && !Brain.Telegraph) FollowThrough=Brain.Delay>.8f?.34f:0.f;
    WasWarning=Brain.Telegraph;
    Elapsed+=Dt;
    FollowThrough=FMath::Max(0.f,FollowThrough-Dt);
    if(Elapsed<1.f/30.f) return;
    Elapsed=0;
    if(GuardRead.phase==DzGuard::Phase::Feint){
        const float Lift=GuardRead.lift();
        if(Brain.Id==DzSickle::Id){
            SickleDrive.time=.41f*Lift;SickleDrive.weight=Lift;
            RenderPose(0,0);
        }else RenderPose(2,Impact*.4f*Lift);
        return;
    }
    if(PatrolModel<0 && Brain.Id==DzSickle::Id){
        // A single gait generator owns foot trajectories, including the support phase.
        RenderPose(0,FMath::Fmod(float(Pulse)/Model.Clips[0].Duration,1.f));
        return;
    }
    if(Brain.Telegraph) RenderPose(2,Impact*(1.f-Brain.Delay/P.Warning));
    else if(FollowThrough>0) RenderPose(2,1.f-(1.f-Impact)*FollowThrough/.34f);
    else RenderPose(0,FMath::Fmod(float(Pulse)/Model.Clips[0].Duration,1.f));
}

/** Sample the target in world space so the hero must actually reach the fallen body. */
FVector ASurvivalBrood::StrikePoint()const
{
    if(Sentinel.rank<0 || !Prone.exposed() || Doll.nodes.empty())return GetActorLocation();
    return PhysicalHip();
}

/** Use the actual pelvis rather than the stationary player capsule for an execution. */
FVector ASurvivalBrood::PhysicalHip()const
{
    if(Doll.nodes.empty())return GetActorLocation();
    const auto P=Doll.nodes[DzSentinel::Pelvis].p;
    return BodySurface->GetComponentTransform().TransformPosition(FVector(P.X,P.Y,P.Z));
}

/** Freeze the live skeleton and keep the capsule available for a follow-up. */
bool ASurvivalBrood::KnockDown(bool Heavy,float Distance,const FVector& Impulse)
{
    if(Dying || !Prone.begin(Heavy,Distance))return false;
    Brain.Delay=FMath::Max(Brain.Delay,Prone.remaining);
    FollowThrough=0;WasWarning=false;Remainder=0;
    if(Sentinel.rank>=0){
        Sentinel.cancel();Sentinel.recovery.reset();Sentinel.assault.shield=false;
        GroundGuard={};RollPhase=-1;RollTravel=0;RollRoute=DzPlayerFall::Route::Back;
        const FVector Local=GetActorTransform().InverseTransformVectorNoScale(Impulse).GetSafeNormal2D();
        DzSentinel::launch(Doll,SentinelPose,{float(Local.X),float(Local.Y),0},125.f);
        return true;
    }
    if(PatrolModel>=0)return true;
    Doll.start(Brain.Form,LastLivePose,int(Model.Bones),{-.25f,-.48f,0},12);
    return true;
}

/** Unblock shots and navigation while the death clip finishes. */
void ASurvivalBrood::Defeat(const FVector& Impulse,float Damage)
{
    if(Dying) return;
    const FVector Local=GetActorTransform().InverseTransformVectorNoScale(Impulse).GetSafeNormal2D();
    if(!Local.IsNearlyZero()){FallX=float(Local.X);FallY=float(Local.Y);}
    FallDamage=Damage;
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    if(Sentinel.rank>=0){
        if(Prone.remaining>0){
            const auto Strike=GetActorTransform().InverseTransformVectorNoScale(Impulse).GetSafeNormal();
            DzSentinel::finishImpulse(Doll,{float(Strike.X)*55,float(Strike.Y)*55,float(Strike.Z)*336});
        }else{
            DzSentinel::launch(Doll,SentinelPose,{FallX,FallY,0},190.f+FMath::Min(80.f,Damage));
        }
        Prone={};Dying=true;Sentinel.cancel();SetLifeSpan(5.f);return;
    }
    if(PatrolModel>=0){Prone={};Dying=true;SetLifeSpan(5.f);return;}
    if(Prone.remaining<=0)Doll.start(Brain.Form,LastLivePose,int(Model.Bones),{FallX,FallY,0},FallDamage);
    Prone={};
    if(FParse::Param(FCommandLine::Get(),TEXT("DuelRagTest")) && FParse::Param(FCommandLine::Get(),TEXT("DuelQA")))
        Fixture(BodySurface->GetComponentLocation(),Impulse.GetSafeNormal2D());
    Dying=true;
    SetLifeSpan(5.f);
}

/** Leave the hero's path clear. Only QA creates these visible, blocking static meshes. */
void ASurvivalBrood::Fixture(const FVector& Origin,const FVector& Direction)
{
    auto* BlockMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!BlockMesh) return;
    int32 BoxKg=0;
    FParse::Value(FCommandLine::Get(),TEXT("DuelBoxKg="),BoxKg);
    const bool TestPhysics=BoxKg==8 || BoxKg==120;
    auto Block=[&](double Distance,double Z,double Width,double Height,double Slope){
        auto* Piece=NewObject<UStaticMeshComponent>(this);
        Piece->SetStaticMesh(BlockMesh);
        Piece->ComponentTags.Add(FName(TEXT("RagFixture")));
        Piece->SetCollisionProfileName(TEXT("BlockAll"));
        Piece->SetWorldLocationAndRotation(Origin+Direction*Distance+FVector(0,0,Z),
            FRotator(Slope,Direction.Rotation().Yaw,0));
        Piece->SetWorldScale3D(FVector(Width/100.,2.15,Height/100.));
        Piece->RegisterComponent();
        if(TestPhysics){
            Piece->SetSimulatePhysics(true);
            Piece->SetMassOverrideInKg(NAME_None,float(BoxKg),true);
            TestBox=Piece;
            BoxStart=Piece->GetComponentLocation();
        }
    };
    if(TestPhysics){Block(148.5,53,77,105,0);return;}
    if(Brain.Form==DzCombat::Species::Warden){
        for(int32 I=0;I<5;++I) Block(75+I*35,7*(I+1),35,14*(I+1),0);
    }else if(Brain.Form==DzCombat::Species::Wraith) Block(120,35,34,70,0);
    else Block(136,9,180,40,18);
}

/** Sweep in both lateral and vertical directions, using the contact normal for friction. */
void ASurvivalBrood::SweepJoint(DzRag::Particle& Joint,float InverseMass)
{
    using namespace DzRag;
    const V From=Joint.old,To=Joint.p;
    const FTransform& Frame=BodySurface->GetComponentTransform();
    const FVector A=Frame.TransformPosition(FVector(From.X,From.Y,From.Z));
    const FVector B=Frame.TransformPosition(FVector(To.X,To.Y,To.Z));
    FHitResult Contact;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(RagdollJoint),false);
    if(GetOwner())Query.AddIgnoredActor(GetOwner());
    Query.AddIgnoredComponent(GetCapsuleComponent());
    Query.AddIgnoredComponent(BodySurface.Get());
    if(!GetWorld()->SweepSingleByChannel(Contact,A,B,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeSphere(Joint.radius*DzNight::sizeOf(Brain.Id)),Query)) return;
    const FVector N=Contact.Normal.GetSafeNormal();
    const FVector Safe=Contact.bStartPenetrating?A+N*(Contact.PenetrationDepth+.08):
        Contact.Location+N*.08+FVector::VectorPlaneProject(B-Contact.Location,N);
    const FVector P=Frame.InverseTransformPosition(Safe);
    const FVector LocalN=Frame.InverseTransformVectorNoScale(N);
    const V Normal{float(LocalN.X),float(LocalN.Y),float(LocalN.Z)};
    Joint.p={float(P.X),float(P.Y),float(P.Z)};
    auto* Other=Contact.GetComponent();
    const bool Dynamic=Other && Other->IsSimulatingPhysics(Contact.BoneName);
    const FVector Speed=Dynamic?Other->GetPhysicsLinearVelocityAtPoint(Contact.ImpactPoint,Contact.BoneName):
        (Other?Other->GetComponentVelocity():FVector::ZeroVector);
    if(!Dynamic && Speed.IsNearlyZero()){
        const V Delta=Joint.p-From;
        Joint.old=Joint.p-(Delta-Normal*dot(Delta,Normal))*.79f;
    }else{
        const FVector LocalSpeed=Frame.InverseTransformVectorNoScale(Speed);
        const V SurfaceSpeed{float(LocalSpeed.X),float(LocalSpeed.Y),float(LocalSpeed.Z)};
        const float InvOther=Dynamic?1.f/FMath::Max(.01f,Other->GetMass()):0.f;
        const auto Result=collide((To-From)*(1.f/Dt),SurfaceSpeed,Normal,InverseMass,InvOther);
        Joint.old=Joint.p-Result.velocity*Dt;
        // Transfer momentum only for an approaching contact, never for depenetration alone.
        if(Dynamic && length(Result.impulse)>.001f){
            if(Other==TestBox.Get()) ++BoxHits;
            const auto I=Result.impulse;
            Other->AddImpulseAtLocation(Frame.TransformVectorNoScale(FVector(I.X,I.Y,I.Z)),
                Contact.ImpactPoint,Contact.BoneName);
        }
    }
    ++WorldContacts;
    if(Contact.GetComponent() && Contact.GetComponent()->ComponentHasTag(TEXT("RagFixture"))) ++FixtureContacts;
}

/** Probe the complete retreat before spending stamina. */
bool ASurvivalBrood::RollCorridor(const ACharacter& Actor,const FVector& Back,const AActor* Ignore)
{
    const auto* Capsule=Actor.GetCapsuleComponent();
    const FVector Start=Actor.GetActorLocation();
    const FVector Travel=Back*DzPlayerFall::RollDistance;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(BackRoll),false,&Actor);
    if(Ignore)Q.AddIgnoredActor(Ignore);
    FHitResult Hit;
    const float H=Capsule->GetScaledCapsuleHalfHeight();
    if(Actor.GetWorld()->SweepSingleByProfile(Hit,Start,Start+Travel,FQuat::Identity,
        Capsule->GetCollisionProfileName(),FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),H-1),Q))return false;
    for(int I=1;I<=4;++I){
        const FVector P=Start+Travel*(I*.25);
        if(!Actor.GetWorld()->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,H+16),ECC_Visibility,Q)
            || !Actor.GetCharacterMovement()->IsWalkable(Hit))return false;
    }
    return true;
}

/** Map local shoulder choice to world movement. */
FVector ASurvivalBrood::RollAxis() const
{
    if(RollRoute==DzPlayerFall::Route::Blocked)return FVector::ZeroVector;
    if(RollRoute==DzPlayerFall::Route::Back)return -GetActorForwardVector();
    return GetActorRightVector()*double(int(RollRoute));
}

/** Probe once per attempt and retain the result until landing. */
bool ASurvivalBrood::SelectRoll(const ACharacter& Mover,bool PreferRight)
{
    RollRoute=DzPlayerFall::chooseRoute(PreferRight,[&](DzPlayerFall::Route Candidate){
        RollRoute=Candidate;
        return RollCorridor(Mover,RollAxis(),this);
    });
    return RollRoute!=DzPlayerFall::Route::Blocked;
}

/** Carry the capsule with the roll while keeping the doll in world space. */
void ASurvivalBrood::TickGuardRoll(float Dt)
{
    auto& Roll=Sentinel.recovery;
    if(Roll.due(Sentinel.rank,Prone.remaining))
        Roll.start(GetCharacterMovement()->IsMovingOnGround() && SelectRoll(*this,Sentinel.rank%2==1),Sentinel.energy);
    if(!Roll.motion.active){
        GroundGuard.prepare(Dt,RollRoute==DzPlayerFall::Route::Blocked && Roll.checked,true,
            Prone.exposed(),Sentinel.energy);
        return;
    }
    const FVector Back=RollAxis();
    const FVector Before=GetActorLocation();
    AddActorWorldOffset(Back*Roll.step(Dt),true);
    const FVector Delta=GetActorLocation()-Before;
    RollTravel+=float(FVector::DotProduct(Delta,Back));
    const auto Local=GetActorTransform().InverseTransformVector(Delta);
    const DzRag::V Shift{float(Local.X),float(Local.Y),float(Local.Z)};
    for(auto& Node:Doll.nodes){Node.p=DzRag::operator-(Node.p,Shift);Node.old=DzRag::operator-(Node.old,Shift);}
    RollPhase=FMath::Min(1.f,Roll.motion.rollTime/DzPlayerFall::RollDuration);
    if(Roll.land(RollTravel)){
        RollPhase=-1;Prone={};Brain.Delay=0;Brain.Stunned=false;
    }
}

/** Integrate articulated contacts before drawing the current pose. */
void ASurvivalBrood::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Wounds.tick(DeltaSeconds);
    if(PlateSpeaker && PlateStop>=0 && GetWorld()->GetTimeSeconds()>=PlateStop){
        PlateSpeaker->Stop();PlateStop=-1;
    }
    if(OrcSpeaker && VoiceStop>=0 && GetWorld()->GetTimeSeconds()>=VoiceStop){
        OrcSpeaker->Stop();VoiceStop=-1;
    }
    if(MovieStep)DeltaSeconds=.02f;
    if(!Dying && Prone.remaining<=0)return;
    if(Dying && DeathTime>=5.f){SetActorTickEnabled(false);return;}
    if(Dying)DeathTime+=DeltaSeconds;
    else Prone.tick(DeltaSeconds);
    if(PatrolModel>=0){RenderPose(0,0);return;}
    if(!Dying && Sentinel.rank>=0 && Sentinel.rank<3)TickGuardRoll(DeltaSeconds);
    Remainder+=FMath::Min(.1f,DeltaSeconds);
    while(Remainder>=DzRag::Dt){
        if(!Dying && RollPhase>=0){
            const float Travel=Sentinel.rank==3?RollTravel:0.f;
            if(RollRoute==DzPlayerFall::Route::Back)DzSentinel::backwardRoll(Doll,RollPhase,Travel);
            else DzSentinel::shoulderRoll(Doll,RollPhase,Travel,int(RollRoute));
        }
        else if(Sentinel.rank>=0 && !Dying)DzSentinel::recover(Doll,Prone.remaining);
        if(!Dying && Sentinel.rank>=0 && RollPhase<0)
            DzSentinel::groundPose(Doll,GroundGuard.lift,GroundGuard.extension());
        Doll.advance([this](DzRag::Particle& Joint,float InverseMass){SweepJoint(Joint,InverseMass);});
        Remainder-=DzRag::Dt;
    }
    if(Sentinel.rank>=0){RenderSentinel();return;}
    RenderPose(0,0);
    if(Dying && !Reported && DeathTime>=2.3f){
        Reported=true;
        if(TestBox.IsValid()){
            const double Travel=FVector::Dist2D(BoxStart,TestBox->GetComponentLocation());
            UE_LOG(LogTemp,Display,TEXT("DuelQA box impulses=%d travel_cm=%.2f moved=%d"),
                BoxHits,Travel,int(BoxHits>0 && Travel>1.));
        }
        UE_LOG(LogTemp,Display,TEXT("DuelQA rag form=%d contacts=%d fixture=%d rootZ=%.1f chestZ=%.1f"),
            int(Brain.Form),WorldContacts,FixtureContacts,Doll.nodes[0].p.Z,Doll.nodes[1].p.Z);
    }
}

/** Probe terrain under each ankle without treating other combatants as ground. */
float ASurvivalBrood::FloorAt(DzRag::V Point) const
{
    const FTransform& Frame=BodySurface->GetComponentTransform();
    const FVector Centre=Frame.TransformPosition(FVector(Point.X,Point.Y,0));
    const FVector Height(0,0,85);
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CreatureFoot),false,this);
    if(GetWorld()->LineTraceSingleByChannel(Hit,Centre+Height,Centre-Height,ECC_WorldStatic,Query)
       && Hit.ImpactNormal.Z>.45 && !Cast<APawn>(Hit.GetActor()))
        return float(Frame.InverseTransformPosition(Hit.ImpactPoint).Z);
    return 0;
}

/** Recoil toward the impact vector, alternating the escape side on frontal hits. */
void ASurvivalBrood::ReactToImpact(const FVector& Impulse)
{
    const FVector Local=GetActorRotation().UnrotateVector(Impulse.GetSafeNormal2D());
    GuardRead.cancel();
    Gait.hit({float(Local.X),float(Local.Y),0});
    if(!Brain.Telegraph && !Brain.Stunned && GetCharacterMovement()->IsMovingOnGround()){
        DodgeSide=FMath::Abs(Local.Y)>.15?(Local.Y>0?1.f:-1.f):-DodgeSide;
        DodgeTime=.39f;
    }
}

/** Launch the real capsule so blocking geometry, gravity and landing remain authoritative. */
bool ASurvivalBrood::TryCreatureMove(const FVector& Gap,bool Clear)
{
    const auto Pattern=DzLocomotion::pattern(Brain.Form);
    auto* Movement=GetCharacterMovement();
    if(Movement->IsFalling())return true;
    if(!Movement->IsMovingOnGround() || Brain.Telegraph || Brain.Stunned)return false;
    if(DodgeTime>0){
        Movement->MaxWalkSpeed=Pattern.dodge*Wounds.pace();
        AddMovementInput(GetActorRightVector(),DodgeSide,true);
        return true;
    }
    if(Wounds.leg>0 || LeapCooldown>0 || Brain.Delay>0)return false;
    const float Distance=float(Gap.Size2D());
    const bool Attack=FMath::Abs(Gap.Z)<45 && DzLocomotion::launch(Brain,Distance,Clear);
    const bool Hop=!Attack && Clear && Gap.Z>45 && Gap.Z<105 && Distance>160 && Distance<360;
    if(!Attack && !Hop)return false;
    const float Flight=Attack?Pattern.flight:.95f;
    const float Horizontal=(Distance-130.f)/Flight;
    LaunchCharacter(Gap.GetSafeNormal2D()*Horizontal+FVector(0,0,-.5f*Movement->GetGravityZ()*Flight),true,true);
    LeapCooldown=3.4f;
    return true;
}

/** Probe the next step before circling. Character movement still sweeps the capsule against walls. */
bool ASurvivalBrood::ReadGuard(float Dt,float Range,bool Clear,bool Guarding,float Facing)
{
    auto* Movement=GetCharacterMovement();
    if(!GuardRead.advance(Brain,Dt,Range,Clear,Movement->IsMovingOnGround() && DodgeTime<=0,Guarding,Facing))
        return false;
    if(GuardRead.phase!=DzGuard::Phase::Circle){
        Movement->StopMovementImmediately();
        return true;
    }
    const FVector Side=GetActorRightVector()*GuardRead.side;
    const FVector Ahead=GetActorLocation()+Side*(GetCapsuleComponent()->GetScaledCapsuleRadius()+36);
    FHitResult Ground;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(GuardFlank),false,this);
    const double Depth=GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Movement->MaxStepHeight;
    if(!GetWorld()->LineTraceSingleByChannel(Ground,Ahead,Ahead-FVector(0,0,Depth),ECC_WorldStatic,Query)
       || !Movement->IsWalkable(Ground)){
        GuardRead.cancel();Movement->StopMovementImmediately();return false;
    }
    Movement->MaxWalkSpeed=GuardRead.speed(Range)*Wounds.pace();
    AddMovementInput(Side,1.f,true);
    return true;
}
