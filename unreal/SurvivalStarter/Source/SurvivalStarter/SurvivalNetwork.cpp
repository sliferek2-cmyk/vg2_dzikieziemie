#include "SurvivalCharacter.h"
#include "Misc/Paths.h"
#include "SurvivalInventoryComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "SurvivalLanProfile.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Crc.h"
#include "UnrealClient.h"

/** Send stock and survival data to the owning connection only. */
void ASurvivalCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ASurvivalCharacter,NetPack,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ASurvivalCharacter,NetBars,COND_OwnerOnly);
}
/** Serialize from server memory rather than accepting a client snapshot. */
void ASurvivalCharacter::SyncOwner(float Seconds){
    if(!HasAuthority() || GetNetMode()==NM_Standalone || !Inventory || !Vitals) return;
    SyncDelay-=Seconds;
    if(SyncDelay>0.) return;
    SyncDelay=.2;
    NetBars=Vitals->GetVitals();
    if(!LanBound) return;
    FlushLanHero();
    if(NetPack!=LastHeroSave) NetPack=LastHeroSave;
}
/** Keep appearance local while replacing inventory, equipment and quest data together. */
void ASurvivalCharacter::OnRepPack(){
    if(!Inventory) return;
    std::vector<int> Words;
    for(int32 Value:NetPack) Words.push_back(Value);
    DzWorld::Snapshot Saved;
    if(!DzLan::Decode(Words,Saved)) return;
    LanBound=true;
    const auto& Prev=Inventory->Training;
    if(Saved.Hero.Total()>Prev.Total()){
        Inventory->TrainingMessage=FString::Printf(TEXT("LAN   %d PD   /   Poziom %d   [Insert]"),Saved.Hero.Total(),Saved.Hero.Level());
        Inventory->TrainingUntil=GetWorld()->GetTimeSeconds()+3.;
    }
    Inventory->Training=Saved.Hero;
    Inventory->Model=Saved.Pack;Inventory->Story=Saved.Story;Inventory->Outfit=Saved.Gear;
    if(bInventoryOpen) RefreshPreview();
}
/** Apply the server survival values after replication. */
void ASurvivalCharacter::OnRepBars(){if(Vitals) Vitals->Vitals=NetBars;}
/** Avoid local mutation for remote commands. */
bool ASurvivalCharacter::ForwardIntent(DzWorld::Intent Op,int32 A,int32 B){
    if(HasAuthority()) return false;
    if(IsLocallyControlled() && StyleRow<0 && DzWorld::Allowed(Op,A,B)) ServerIntent(static_cast<int32>(Op),A,B);
    return true;
}
/** Reuse the authority's original reach, knowledge, collision, capacity and payment rules. */
void ASurvivalCharacter::ServerIntent_Implementation(int32 Code,int32 A,int32 B){
    using DzWorld::Intent;
    const auto Op=static_cast<Intent>(Code);
    if(!LanBound || !Inventory || !Vitals || Vitals->GetVitals().Health<=0 || !DzWorld::Allowed(Op,A,B)) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now<NextIntent) return;
    NextIntent=Now+.04;
    switch(Op){
        case Intent::Use:
            if(B && SurvivalEquipment::EquipmentSlot(Inventory->GetSlot(A).Type)!=SurvivalEquipment::Slot::Count) Inventory->Equip(A);
            else Inventory->UseItem(A,Vitals);
            break;
        case Intent::Equip:Inventory->EquipTo(A,B);break;
        case Intent::Remove:Inventory->Unequip(A);break;
        case Intent::Move:Inventory->MoveItem(A,B);break;
        case Intent::Split:Inventory->SplitItem(A);break;
        case Intent::Merge:Inventory->MergeBackpack();break;
        case Intent::Drop:SelectedSlot=A;DropSelected(B!=0);break;
        case Intent::Learn:Inventory->LearnRecipe(A);break;
        case Intent::Craft:Inventory->Craft(A,B);break;
        case Intent::Interact:Interact();break;
        case Intent::Swing:EquippedTool=static_cast<SurvivalHarvest::Tool>(A);SwingTool();break;
        case Intent::Build:BuildPiece=static_cast<SurvivalBuild::Piece>(A);BuildQuarter=B;PlaceBuild();break;
        case Intent::Demolish:bBuildMode=true;DemolishBuild();bBuildMode=false;break;
    }
}

namespace DzLanFiles {
/** The automated host and guest never touch gameplay slots. */
static bool Test(){
    return FParse::Param(FCommandLine::Get(),TEXT("DZLanQA"));
}
/** Keep a random identifier on this installation, independent of display names and IP addresses. */
static bool Identity(FGuid& Key,bool Host){
    const FString Slot=Test()?(Host?TEXT("DZH_TestHost"):TEXT("DZH_TestGuest")):TEXT("DZH_LocalIdentity");
    TArray<uint8> Data;
    if(UGameplayStatics::DoesSaveGameExist(Slot,0)){
        if(!UGameplayStatics::LoadDataFromSlot(Data,Slot,0) || Data.Num()!=int32(sizeof(FGuid))) return false;
        FMemory::Memcpy(&Key,Data.GetData(),sizeof(Key));
        return Key.IsValid();
    }
    Key=FGuid::NewGuid();
    Data.SetNumUninitialized(sizeof(Key));
    FMemory::Memcpy(Data.GetData(),&Key,sizeof(Key));
    return UGameplayStatics::SaveDataToSlot(Data,Slot,0);
}
/** The two alternating disk records live on the host. */
static FString Slot(const FGuid& Key,int Index){
    return FString::Printf(TEXT("DZH_%s_%s_%d"),Test()?TEXT("QA"):TEXT("LAN"),*Key.ToString(EGuidFormats::Digits),Index);
}
/** Return zero for missing or damaged generations. Never expose an unchecked payload. */
static int Read(const FGuid& Key,int Index,TArray<int32>& Out){
    TArray<uint8> Data;
    if(!UGameplayStatics::LoadDataFromSlot(Data,Slot(Key,Index),0) || Data.Num()<12 ||
        Data.Num()%4 || Data.Num()>8+4*DzLan::MaxWords) return 0;
    uint32 Check=0;
    int32 Generation=0;
    FMemory::Memcpy(&Check,Data.GetData(),4);
    FMemory::Memcpy(&Generation,Data.GetData()+4,4);
    if(Generation<1 || Generation>=2000000000 || Generation%2!=Index ||
        Check!=FCrc::MemCrc32(Data.GetData()+4,Data.Num()-4)) return 0;
    std::vector<int> Words((Data.Num()-8)/4);
    FMemory::Memcpy(Words.data(),Data.GetData()+8,Data.Num()-8);
    DzWorld::Snapshot Candidate;
    if(!DzLan::Decode(Words,Candidate)) return 0;
    Out.Reset();
    for(int Value:Words) Out.Add(Value);
    return Generation;
}
/** Write only the inactive slot and verify the bytes before acknowledging a purchase. */
static bool Write(const FGuid& Key,int32 Generation,const TArray<int32>& Values){
    TArray<uint8> Data;
    Data.SetNumUninitialized(8+Values.Num()*4);
    FMemory::Memcpy(Data.GetData()+4,&Generation,4);
    FMemory::Memcpy(Data.GetData()+8,Values.GetData(),Values.Num()*4);
    const uint32 Check=FCrc::MemCrc32(Data.GetData()+4,Data.Num()-4);
    FMemory::Memcpy(Data.GetData(),&Check,4);
    TArray<int32> Verify;
    return UGameplayStatics::SaveDataToSlot(Data,Slot(Key,Generation%2),0) &&
        Read(Key,Generation%2,Verify)==Generation && Verify==Values;
}
}

/** Build the owner's frame from live authoritative values. */
bool ASurvivalCharacter::EncodeLanHero(TArray<int32>& Out) const
{
    DzWorld::Snapshot State;
    State.Pack=Inventory->Model;
    State.Gear=Inventory->Outfit;
    State.Story=Inventory->Story;
    State.Hero=Inventory->Training;
    DzWorld::Stream Data;
    if(!DzLan::Transfer(Data,State)) return false;
    Out.Reset();
    for(int Value:Data.Words) Out.Add(Value);
    return true;
}

/** Do not rewrite an unchanged inventory or use a client-supplied snapshot. */
void ASurvivalCharacter::FlushLanHero()
{
    if(!LanBound || !HasAuthority() || !LanHeroKey.IsValid() || !Inventory) return;
    TArray<int32> Current;
    if(!EncodeLanHero(Current) || Current==LastHeroSave) return;
    if(!DzLanFiles::Write(LanHeroKey,HeroGeneration+1,Current)){
        UE_LOG(LogTemp,Warning,TEXT("LAN profile write failed. Previous generation retained."));
        return;
    }
    ++HeroGeneration;
    LastHeroSave=MoveTemp(Current);
}

/** Restore the newest good slot once. Refuse concurrent claims and corrupt profile resets. */
void ASurvivalCharacter::ServerBindHero_Implementation(FGuid Key)
{
    if(!Key.IsValid() || LanBound || !Inventory || !Controller || GetNetMode()==NM_Standalone) return;
    for(TActorIterator<ASurvivalCharacter> It(GetWorld());It;++It)
        if(*It!=this && It->LanHeroKey==Key) return;
    TArray<int32> A,B;
    const int First=DzLanFiles::Read(Key,0,A),Second=DzLanFiles::Read(Key,1,B);
    HeroGeneration=FMath::Max(First,Second);
    if(HeroGeneration){
        LastHeroSave=First>Second?A:B;
        std::vector<int> Words;
        for(int Value:LastHeroSave) Words.push_back(Value);
        DzWorld::Snapshot State;
        if(!DzLan::Decode(Words,State)) return;
        Inventory->Model=State.Pack;
        Inventory->Outfit=State.Gear;
        Inventory->Story=State.Story;
        Inventory->Training=State.Hero;
    }else if(UGameplayStatics::DoesSaveGameExist(DzLanFiles::Slot(Key,0),0) ||
             UGameplayStatics::DoesSaveGameExist(DzLanFiles::Slot(Key,1),0)){
        UE_LOG(LogTemp,Warning,TEXT("LAN profile damaged. No overwrite."));
        return;
    }
    LanHeroKey=Key;
    LanBound=true;
    SyncDelay=0.;
    FlushLanHero();
}

/** Accept an owning client's decision only at the expected current rank. */
void ASurvivalCharacter::ServerTrainHero_Implementation(int32 Row,bool Attribute,int32 Expected)
{
    if(!LanBound || !Inventory || !Vitals || Vitals->GetVitals().Health<=0.f) return;
    if(DzLan::Spend(Inventory->Training,Inventory->Story,Row,Attribute,Expected)){
        FlushLanHero();
        SyncDelay=0.;
        ForceNetUpdate();
    }
}

/** Possession can arrive after BeginPlay. Only the local pawn presents its identifier. */
void ASurvivalCharacter::TickLanHero()
{
    if(!Controller || !Inventory) return;
    if(IsLocallyControlled() && !LanRequested){
        LanRequested=true;
        FGuid Key;
        if(DzLanFiles::Identity(Key,HasAuthority())) ServerBindHero(Key);
        else Inventory->SetNotice(TEXT("LAN: błąd profilu. Sprawdź zapis na dysku."));
    }
    if(DzLanFiles::Test() && LanBound) CheckLanHero();
}

/** Create distinct fixtures on authority. Each owner spends via the normal input and RPC handlers. */
void ASurvivalCharacter::CheckLanHero()
{
    const bool Reload=FParse::Param(FCommandLine::Get(),TEXT("DZLanRead"));
    const bool Host=HasAuthority() && IsLocallyControlled();
    const int Row=Host?DzHero::Wood:DzHero::Ore;
    const int XP=Host?12:30;
    if(HasAuthority() && !LanChecked){
        LanChecked=true;
        if(!Reload && HeroGeneration==1 && !Inventory->Training.Total()){
            Inventory->TalkToMentor();
            Inventory->PracticeHero(DzHero::Battle);
            if(!Host) Inventory->PracticeHero(DzHero::Battle);
            if(Host) Inventory->PracticeHero(DzHero::Wood,6);
            else for(int I=0;I<6;++I) Inventory->PracticeHero(DzHero::Ore);
            FlushLanHero();
        }
    }
    if(!IsLocallyControlled()) return;
    const auto& P=Inventory->Training;
    if(P.Total()!=(Host?10:20) || P.Practice[Row]!=XP || P.Level()!=(Host?2:3)) return;
    if(!HeroSheetOpen) ToggleHeroSheet();
    HeroSelection=Row;
    if(!Reload && !LanSent){
        LanSent=true;
        // Repeat a press on the exact same socket before the guest receives its update.
        AttributesOpen=false;
        SampleTreeMouse(Host?133.f:363.f,679.f);
        InventoryClick();
        InventoryClick();
        ToggleAttributes();
        SampleTreeMouse(Host?133.f:363.f,679.f);
        InventoryClick();
        ToggleAttributes();
    }
    if(P.Talents[Row]!=1 || P.Attributes[Row]!=1 || !SheetVisible()) return;
    if(LanCaptureTime==0.){
        LanCaptureTime=GetWorld()->GetTimeSeconds()+1.;
        UE_LOG(LogTemp,Display,TEXT("DZLAN PASS host=%d reload=%d xp=%d level=%d talent=1 attribute=1"),int(Host),int(Reload),P.Total(),P.Level());
    }
    if(Host && GetWorld()->GetTimeSeconds()>=LanCaptureTime && LanCaptureTime>0.){
        const FString Name=Reload?TEXT("Cechy.png"):TEXT("Umiejetnosci.png");
        AttributesOpen=Reload;
        if(Reload)SampleTreeMouse(148,583);
        else SampleTreeMouse(148,686);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
        LanCaptureTime=-1.;
    }
}
