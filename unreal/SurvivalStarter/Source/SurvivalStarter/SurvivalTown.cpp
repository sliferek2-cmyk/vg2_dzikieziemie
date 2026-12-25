#include "SurvivalCharacter.h"
#include "SurvivalFieldUI.h"
#include "GameFramework/PlayerController.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalClimateDirector.h"
#include "EngineUtils.h"
#include "Engine/World.h"

/** Keep the overlay separate from backpack and appearance controls. */
void ASurvivalCharacter::ToggleTown(){
    if(bInventoryOpen || MenuVisible || bBuildMode || HeroSheetOpen)return;
    const auto* PC=Cast<APlayerController>(Controller);
    if(PC && PC->IsInputKeyDown(EKeys::LeftShift)){
        bTownPanel=true;
        TownAction=int(DzWorld::Action::Sell);
    }else bTownPanel=!bTownPanel;
    if(bTownPanel){Atlas=false;bJournalOpen=false;}
}
/** Cycle the list without accepting an untrusted action index. */
void ASurvivalCharacter::NextTown(){
    if(bTownPanel && !MenuVisible && !HeroSheetOpen && !bInventoryOpen) TownAction=(TownAction+1)%static_cast<int>(DzWorld::Action::Count);
}
/** Select the next material or crop. */
void ASurvivalCharacter::NextGoods(){
    if(bTownPanel && !MenuVisible && !HeroSheetOpen && !bInventoryOpen && DzFieldUI::UsesGoods(TownAction)) TownGoods=TownGoods%(TownAction==static_cast<int>(DzWorld::Action::Sow)?3:34)+1;
}
/** Send the intent only, without client prices or resulting quantities. */
void ASurvivalCharacter::UseTown(){if(bTownPanel && !MenuVisible && !HeroSheetOpen && !bInventoryOpen) ServerTown(TownAction,TownAction==static_cast<int>(DzWorld::Action::Sow)?(TownGoods-1)%3+1:TownGoods);}
/** Rate limit and use server stock. Transfers use the server backpack. */
void ASurvivalCharacter::ServerTown_Implementation(int32 CommandId,int32 GoodsId)
{
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0 || bInventoryOpen ||
       CommandId<0 || CommandId>=static_cast<int>(DzWorld::Action::Count) || GoodsId<1 || GoodsId>34) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now<NextTownUse) return;
    NextTownUse=Now+.15;

    for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){
        const auto Before=Inventory->Story.GetStage();
        const bool Ok=It->Settlement.ApplyForStory(static_cast<DzWorld::Action>(CommandId),GoodsId,Inventory->Model,It->Stations(),Inventory->Story);
        if(Ok && Before!=Inventory->Story.GetStage()) Inventory->ReportProgress(true);
        else if(!Ok) Inventory->SetNotice(TEXT("Odmowa wymiany. Sprawdź zapasy i wymagane budynki."));
        else if(CommandId==int(DzWorld::Action::Sell)) Inventory->SetNotice(TEXT("Sprzedano deskę   •   +2 monety"));
        else if(CommandId==int(DzWorld::Action::Buy)) Inventory->SetNotice(TEXT("Kupiono rację   •   −3 monety"));
        else Inventory->SetNotice(TEXT("Zaktualizowano osadę."));
        return;
    }
}
/** Update only living, active authoritative players, using facts already counted by the world. */
void ASurvivalCharacter::ObserveSettlement(const DzWorld::Town& Town,const DzWorld::Sites& Sites)
{
    if(!HasAuthority() || bStartingStyle || !HasActorBegunPlay() || IsActorBeingDestroyed() || !IsValid(Inventory.Get()) || !IsValid(Vitals.Get()) || Vitals->GetVitals().Health<=0.f ||
       !SurvivalStory::NeedsTownObservation(Inventory->Story.GetStage())) return;
    Inventory->ReportProgress(Town.ObserveStory(Inventory->Story,Sites));
}
/** Show queue, growth and role information using the replicated status. */
FString ASurvivalCharacter::TownText() const
{
    if(!bTownPanel || bInventoryOpen || !Inventory) return FString();
    static_assert(static_cast<int>(DzWorld::Action::Count)==13,"Check settlement action labels");
    static const TCHAR* Actions[]={TEXT("Odłóż sztukę"),TEXT("Pobierz sztukę"),TEXT("Zaczerpnij wody ze studni"),
        TEXT("Warsztat   •   1 drewno na 2 deski"),TEXT("Palenisko   •   jajko i drewno na 2 racje"),
        TEXT("Zasiej za 1 rację"),TEXT("Podlej za 1 wodę"),TEXT("Zbierz plon"),TEXT("Kup kurę za 2 racje"),
        TEXT("Przyjmij osadnika za 4 racje"),TEXT("Praca   •   0 odpoczynek / 1 studnia / 2 pole"),
        TEXT("Sprzedaj deskę"),TEXT("Kup rację żywności")};
    const TCHAR* Seeds[]={TEXT("Pszenica"),TEXT("Daktyle"),TEXT("Taro")};
    FString Name=Actions[TownAction];
    if(DzFieldUI::UsesGoods(TownAction)){
        Name+=TEXT("   •   ");
        Name+=TownAction==int(DzWorld::Action::Sow)?FString(Seeds[(TownGoods-1)%3]):
            USurvivalInventoryComponent::ItemName(static_cast<ESurvivalItem>(TownGoods));
    }
    return Name;
}
