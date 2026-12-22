#include "SurvivalBrood.h"
#include "SurvivalTarantula.h"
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
const TCHAR* ASurvivalBrood::Title(DzCombat::Species Form)
{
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
    switch(Brain.Form){
    case DzCombat::Species::Hound:return TEXT("PAZURY!");
    case DzCombat::Species::Warden:return TEXT("ZMIAŻDŻENIE!");
    case DzCombat::Species::Wraith:return TEXT("WYSSANIE!");
    default:return TEXT("Ugryzienie!");
    }
}

/** Load only the selected skin. Missing content aborts instead of showing an invisible target. */
bool ASurvivalBrood::Configure(DzCombat::Species Form)
{
    static const TCHAR* Assets[]={TEXT("tarantula"),TEXT("werewolf"),TEXT("horned-demon"),TEXT("antler-wraith")};
    const int32 Index=int32(Form);
    if(Index<0 || Index>=int32(DzCombat::Species::Count)) return false;
    TArray<uint8> Bytes;
    const FString Path=FPaths::ProjectContentDir()/(FString(Assets[Index])+TEXT(".dzb"));
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SurvivalArt/TreeWind/M_Brood.M_Brood"));
    if(!Surface || !FFileHelper::LoadFileToArray(Bytes,*Path) || !Model.Load(Bytes.GetData(),Bytes.Num())){
        UE_LOG(LogTemp,Error,TEXT("Bestiary unavailable: %s"),Assets[Index]);
        return false;
    }
    if(Form==DzCombat::Species::Spider && Model.Bones!=35) return false;
    Brain.Reset(Form);
    GetCharacterMovement()->MaxWalkSpeed=DzCombat::Traits(Form).Speed;
    constexpr float Halves[]={48,89,116,102};
    constexpr float Radii[]={48,43,54,39};
    const float Half=Halves[Index];
    AddActorWorldOffset(FVector(0,0,Half-61.f));
    GetCapsuleComponent()->SetCapsuleSize(Radii[Index],Half);
    BodySurface->SetRelativeLocation(FVector(0,0,-Half));
    BodySurface->SetMaterial(0,Surface);
    const int32 Count=int32(Model.Vertices.size());
    Positions.SetNumUninitialized(Count);Normals.SetNumUninitialized(Count);
    Colors.Reserve(Count);Channels.Reserve(Count);
    for(const auto& V:Model.Vertices){
        Colors.Emplace(V.Color[0],V.Color[1],V.Color[2],255);
        Channels.Emplace(V.Color[3]/255.,0.);
    }
    RenderPose(0,0,true);
    UE_LOG(LogTemp,Display,TEXT("DuelQA model=%s vertices=%d bones=%d"),Assets[Index],Count,int32(Model.Bones));
    return true;
}

/** Deform rest coordinates and normals from the per-joint animation, preserving mesh topology. */
void ASurvivalBrood::RenderPose(int32 Clip,float Phase,bool Initial)
{
    DzBestiary::Matrix Palette[128];
    const bool Spider=Brain.Form==DzCombat::Species::Spider;
    if(Spider && Dying) DzTarantula::Pose(LastSpiderPose,Palette,DeathTime);
    else {
        Model.Sample(Clip,Phase,Palette);
        if(Spider) FMemory::Memcpy(LastSpiderPose,Palette,sizeof(LastSpiderPose));
    }
    double Lowest=1000.;
    for(int32 I=0;I<Positions.Num();++I){
        float P[3]={},N[3]={};
        DzBestiary::Skin(Model.Vertices[I],Palette,P,N);
        Positions[I]=FVector(P[0],P[1],P[2]);
        if(Spider && Dying) Lowest=FMath::Min(Lowest,Positions[I].Z);
        Normals[I]=FVector(N[0],N[1],N[2]).GetSafeNormal();
    }
    // Settle the entire mesh on its original support plane without stretching legs.
    if(Spider && Dying){
        const double Correction=(.25-Lowest)*DzTarantula::Ease(DeathTime/.23f);
        for(auto& Pos:Positions) Pos.Z+=Correction;
    }
    if(Initial){
        TArray<int32> Faces;
        Faces.Append(Model.Indices.data(),int32(Model.Indices.size()));
        BodySurface->CreateMeshSection(0,Positions,Faces,Normals,Channels,Colors,TArray<FProcMeshTangent>(),false);
    }else BodySurface->UpdateMeshSection(0,Positions,Normals,Channels,Colors,TArray<FProcMeshTangent>());
}

/** Sync maximum reach to the hit frame. The tarantula has a separate threat display. */
void ASurvivalBrood::PoseLegs(float Dt)
{
    Pulse+=Dt;
    const auto P=DzCombat::Traits(Brain.Form);
    const float Impact=Brain.Form==DzCombat::Species::Spider?.79f:.57f;
    const float Speed=float(GetVelocity().Size2D());
    Motion+=Dt*Speed/P.Speed;
    if(WasWarning && !Brain.Telegraph) FollowThrough=Brain.Delay>.8f?.34f:0.f;
    WasWarning=Brain.Telegraph;
    Elapsed+=Dt;
    FollowThrough=FMath::Max(0.f,FollowThrough-Dt);
    if(Elapsed<1.f/30.f) return;
    Elapsed=0;
    if(Brain.Telegraph) RenderPose(2,Impact*(1.f-Brain.Delay/P.Warning));
    else if(FollowThrough>0) RenderPose(2,1.f-(1.f-Impact)*FollowThrough/.34f);
    else if(Speed>5) RenderPose(1,FMath::Fmod(Motion/Model.Clips[1].Duration,1.f));
    else RenderPose(0,FMath::Fmod(float(Pulse)/Model.Clips[0].Duration,1.f));
}

/** Unblock shots and navigation while the death clip finishes. */
void ASurvivalBrood::Defeat()
{
    GetCharacterMovement()->DisableMovement();
    SetActorEnableCollision(false);

    Dying=true;
    SetLifeSpan(Brain.Form==DzCombat::Species::Spider?5.f:Model.Clips[3].Duration+.15f);
}

/** Sample the one-shot death clip only after defeat. */
void ASurvivalBrood::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Dying) return;
    DeathTime+=DeltaSeconds;
    RenderPose(3,DeathTime/Model.Clips[3].Duration);
    if(Brain.Form==DzCombat::Species::Spider && DeathTime>=DzTarantula::End){
        UE_LOG(LogTemp,Display,TEXT("DuelQA spider settled bones=35"));
        SetActorTickEnabled(false);
    }
}
