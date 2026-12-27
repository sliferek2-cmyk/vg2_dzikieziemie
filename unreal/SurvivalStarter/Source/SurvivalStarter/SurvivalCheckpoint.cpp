#include "SurvivalCharacter.h"
#include "SurvivalClimateDirector.h"
#include "SurvivalBuildActor.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalResourceActor.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalVitalsComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Misc/Crc.h"
#include "GameFramework/Controller.h"

namespace DzCheckpoint {
/** Map-scoped dual slots prevent an interrupted write from losing the previous checkpoint. */
static FString Slot(UWorld* World,int Index){
    if(FParse::Param(FCommandLine::Get(),TEXT("DZHeroQA")) && FParse::Param(FCommandLine::Get(),TEXT("DZCheck")))
        return FString::Printf(TEXT("DZ_HeroQA_%d"),Index);
    if(FParse::Param(FCommandLine::Get(),TEXT("Dolina1000"))) return FString::Printf(TEXT("DZ_MiraBiomes_%s_%d"),
        FParse::Param(FCommandLine::Get(),TEXT("DZCheck"))?TEXT("QA"):TEXT("Play"),Index);
    if(FParse::Param(FCommandLine::Get(),TEXT("Dom50"))) return FString::Printf(TEXT("DZ_House50_%s_%d"),
        FParse::Param(FCommandLine::Get(),TEXT("HouseQA"))?TEXT("QA"):TEXT("Play"),Index);
    if(FParse::Param(FCommandLine::Get(),TEXT("WearCheck")) && FParse::Param(FCommandLine::Get(),TEXT("DZCheck")))
        return FString::Printf(TEXT("DZ_QA_Wear_%d"),Index);
    return FString::Printf(TEXT("DZ_%08x_%d"),FCrc::StrCrc32(*UGameplayStatics::GetCurrentLevelName(World,true)),Index);
}
/** Validate all bytes before exposing any saved values to the live game. */
static int Read(UWorld* World,int Index,DzWorld::Snapshot& Out){
    TArray<uint8> Data;
    if(!UGameplayStatics::LoadDataFromSlot(Data,Slot(World,Index),0) || Data.Num()<12 ||
       Data.Num()>1048576 || Data.Num()%4) return 0;
    uint32 Check=0;
    int Sequence=0;
    FMemory::Memcpy(&Check,Data.GetData(),4);
    if(Check!=FCrc::MemCrc32(Data.GetData()+4,Data.Num()-4)) return 0;
    FMemory::Memcpy(&Sequence,Data.GetData()+4,4);
    if(Sequence<=0 || Sequence>=2000000000) return 0;
    DzWorld::Stream Input;
    Input.Reading=true;
    Input.Words.resize((Data.Num()-8)/4);
    FMemory::Memcpy(Input.Words.data(),Data.GetData()+8,Data.Num()-8);
    DzWorld::Snapshot Candidate;
    if(!Candidate.Save(Input,Slot(World,Index).StartsWith(TEXT("DZ_MiraBiomes_")))) return 0;
    Out=MoveTemp(Candidate);
    return Sequence;
}
/** Select the highest valid generation for this map. */
static int Latest(UWorld* World,DzWorld::Snapshot& Out){
    DzWorld::Snapshot Other;
    const int A=Read(World,0,Out),B=Read(World,1,Other);
    if(B>A) Out=MoveTemp(Other);
    return FMath::Max(A,B);
}
/** Write only to the inactive slot, then re-read it. */
static bool Write(UWorld* World,DzWorld::Snapshot& State){
    static_assert(sizeof(int)==4,"Checkpoint word size");
    DzWorld::Stream Output;
    if(!State.Save(Output) || Output.Words.size()>262142) return false;
    DzWorld::Snapshot Previous;
    const int Sequence=Latest(World,Previous)+1;
    TArray<uint8> Data;
    Data.SetNumUninitialized(8+static_cast<int32>(Output.Words.size())*4);
    FMemory::Memcpy(Data.GetData()+4,&Sequence,4);
    FMemory::Memcpy(Data.GetData()+8,Output.Words.data(),Data.Num()-8);
    const uint32 Check=FCrc::MemCrc32(Data.GetData()+4,Data.Num()-4);
    FMemory::Memcpy(Data.GetData(),&Check,4);
    return UGameplayStatics::SaveDataToSlot(Data,Slot(World,Sequence%2),0) &&
        Read(World,Sequence%2,Previous)==Sequence;
}
/** Capture a world-space pose at centimetre resolution. */
static DzWorld::Pose Position(const AActor& Actor){
    const FVector P=Actor.GetActorLocation();
    return {FMath::RoundToInt32(P.X),FMath::RoundToInt32(P.Y),FMath::RoundToInt32(P.Z),
            FMath::RoundToInt32(Actor.GetActorRotation().Yaw)};
}
/** Reconstruct a unit scale transform. */
static FTransform Transform(const DzWorld::Pose& P){
    return FTransform(FRotator(0,P.Yaw,0),FVector(P.X,P.Y,P.Z));
}
/** Capture paid construction and remaining loose resources. */
static void CaptureObjects(UWorld* World,DzWorld::Snapshot& State){
    for(TActorIterator<ASurvivalBuildActor> It(World);It;++It) if(It->IsPlayerBuilt()){
        DzWorld::Record R;R.At=Position(**It);R.Type=SurvivalBuild::Code(It->GetPiece(),It->Surface());R.Wear=It->Wear;R.Lit=It->IsLit();R.Profile=It->HouseShape;
        State.Objects[0].push_back(R);
    }
    for(TActorIterator<ASurvivalResourceActor> It(World);It;++It) if(It->Quantity>0){
        DzWorld::Record R;R.At=Position(**It);R.Amount=It->Quantity;
        R.Type=It->ItemType==ESurvivalItem::None?(It->WaterRestore>0 && It->FoodRestore<=0?2:1):static_cast<int>(It->ItemType);
        State.Objects[1].push_back(R);
    }
}
/** Recreate paid structures and loose stacks without charging or rewarding players. */
static bool StageObjects(UWorld* World,const DzWorld::Snapshot& State,TArray<AActor*>& Created){
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    for(const auto& R:State.Objects[0]){
        auto* A=World->SpawnActor<ASurvivalBuildActor>(ASurvivalBuildActor::StaticClass(),Transform(R.At),Params);
        if(!A) return false;
        Created.Add(A);A->SetPiece(static_cast<SurvivalBuild::Piece>(R.Type%SurvivalBuild::Stride),R.Type/SurvivalBuild::Stride);A->DressHouse(R.Profile);A->Wear=R.Wear;A->SetCandle(R.Lit);A->MarkPaid();
    }
    for(const auto& R:State.Objects[1]){
        auto* A=World->SpawnActor<ASurvivalResourceActor>(ASurvivalResourceActor::StaticClass(),Transform(R.At),Params);
        if(!A) return false;
        Created.Add(A);A->ItemType=static_cast<ESurvivalItem>(R.Type);A->Quantity=R.Amount;A->RefreshAppearance();
    }
    return true;
}
}

/** Save a single authoritative solo frame, excluding the editor draft. */
void ASurvivalCharacter::SaveWorld(){
    if(GetNetMode()!=NM_Standalone || !Inventory || !Vitals || bInventoryOpen || Vitals->GetVitals().Health<=0) return;
    DzWorld::Snapshot State;
    State.Mira=Mira; State.WithMira=Valley.IsValid();
    State.Exploration=Exploration;State.Goods=LocalGoods;
    State.BuilderKit=DemoGrant;
    State.Player=DzCheckpoint::Position(*this);
    State.Pack=Inventory->Model;State.Gear=Inventory->Outfit;State.Story=Inventory->Story;State.Hero=Inventory->Training;State.Look=Appearance;
    const auto V=Vitals->GetVitals();
    int I=0;
    for(float Value:{V.Health,V.Hunger,V.Thirst,V.Stamina}) State.Bars[I++]=FMath::RoundToInt(Value*1000.f);
    for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){
        State.Seconds=FMath::FloorToInt(It->ElapsedSeconds);State.Village=It->Settlement;break;
    }
    DzCheckpoint::CaptureObjects(GetWorld(),State);
    for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It){
        DzWorld::Record R;R.At=DzCheckpoint::Position(**It);R.Node=It->Model;State.Objects[2].push_back(R);
    }
    const bool Written=DzCheckpoint::Write(GetWorld(),State);
    Inventory->SetNotice(Written?TEXT("Zapisano. F6 w kreatorze wczyta grę."):TEXT("Zapis nie powiódł się."));
    if(FParse::Param(FCommandLine::Get(),TEXT("HouseQA"))) UE_LOG(LogTemp,Display,TEXT("HouseQA save=%d"),Written);
    if(FParse::Param(FCommandLine::Get(),TEXT("WearCheck"))) UE_LOG(LogTemp,Display,TEXT("WearQA F5 ok=%d"),Written);
}

/** Stage the complete replacement before removing any initial actors. */
void ASurvivalCharacter::LoadWorld(){
    if(!bStartingStyle || GetNetMode()!=NM_Standalone || !Inventory || !Vitals) return;
    DzWorld::Snapshot State;
    if(!DzCheckpoint::Latest(GetWorld(),State)){Inventory->SetNotice(TEXT("No valid checkpoint for this map"));return;}
    ApplyCheckpoint(State);
    if(FParse::Param(FCommandLine::Get(),TEXT("HouseQA"))) UE_LOG(LogTemp,Display,TEXT("HouseQA load=%d"),!bStartingStyle);
}

/** Share transactional actor restoration between native and imported worlds. */
void ASurvivalCharacter::ApplyCheckpoint(const DzWorld::Snapshot& State){
    TArray<AActor*> Old,Created;
    for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It) if(It->IsPlayerBuilt()) Old.Add(*It);
    for(TActorIterator<ASurvivalResourceActor> It(GetWorld());It;++It) Old.Add(*It);
    for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It) Old.Add(*It);
    bool Ready=DzCheckpoint::StageObjects(GetWorld(),State,Created);
    for(const auto& R:State.Objects[2]){
        if(!Ready) break;
        const auto T=DzCheckpoint::Transform(R.At);
        auto* A=GetWorld()->SpawnActorDeferred<ASurvivalHarvestActor>(ASurvivalHarvestActor::StaticClass(),T,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!A){Ready=false;break;}
        Created.Add(A);
        A->bRock=R.Node.GetKind()!=SurvivalHarvest::Kind::Tree;
        A->Mineral=R.Node.GetKind()==SurvivalHarvest::Kind::Iron?1:R.Node.GetKind()==SurvivalHarvest::Kind::Copper?2:0;
        A->FinishSpawning(T);A->Model=R.Node;A->RefreshVisual();
    }
    if(!Ready){for(auto* A:Created) A->Destroy();Inventory->SetNotice(TEXT("Restore failed"));return;}
    for(auto* A:Old) A->Destroy();
    ClearGreatHunts();
    Mira=State.Mira;MigrationFraction=0.;
    Exploration=State.Exploration;LastChartPixel=-1;LocalGoods=State.Goods;GoodsClock=0.f;
    DemoGrant=State.BuilderKit;
    Inventory->Model=State.Pack;Inventory->Outfit=State.Gear;Inventory->Story=State.Story;Inventory->Training=State.Hero;Inventory->TrainingUntil=0.;Appearance=State.Look;
    auto& V=Vitals->Vitals;
    V.Health=State.Bars[0]*.001f;V.Hunger=State.Bars[1]*.001f;V.Thirst=State.Bars[2]*.001f;V.Stamina=State.Bars[3]*.001f;
    for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){
        It->ElapsedSeconds=static_cast<float>(State.Seconds);It->Settlement=State.Village;break;
    }
    const auto T=DzCheckpoint::Transform(State.Player);
    SetActorLocationAndRotation(T.GetLocation(),T.GetRotation(),false,nullptr,ETeleportType::TeleportPhysics);
    if(MiraBuilt&&Valley.IsValid())MiraMigration(0.f);
    if(Controller) Controller->SetControlRotation(T.Rotator());
    EnterWorld();
    Inventory->SetNotice(TEXT("Wczytano świat"));
}
