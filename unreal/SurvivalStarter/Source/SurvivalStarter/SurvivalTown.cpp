#include "SurvivalCharacter.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalClimateDirector.h"
#include "EngineUtils.h"
#include "Engine/World.h"

/** Keep the overlay separate from backpack and appearance controls. */
void ASurvivalCharacter::ToggleTown(){if(!bInventoryOpen) bTownPanel=!bTownPanel;}
/** Cycle the list without accepting an untrusted action index. */
void ASurvivalCharacter::NextTown(){
    if(bTownPanel && !bInventoryOpen) TownAction=(TownAction+1)%static_cast<int>(DzWorld::Action::Count);
}
/** Select the next material or crop. */
void ASurvivalCharacter::NextGoods(){
    if(bTownPanel && !bInventoryOpen) TownGoods=TownGoods%(TownAction==static_cast<int>(DzWorld::Action::Sow)?3:34)+1;
}
/** Send the intent only, without client prices or resulting quantities. */
void ASurvivalCharacter::UseTown(){if(bTownPanel && !bInventoryOpen) ServerTown(TownAction,TownAction==static_cast<int>(DzWorld::Action::Sow)?(TownGoods-1)%3+1:TownGoods);}
/** Rate limit and use server stock. Transfers use the server backpack. */
void ASurvivalCharacter::ServerTown_Implementation(int32 CommandId,int32 GoodsId)
{
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0 || bInventoryOpen ||
       CommandId<0 || CommandId>=static_cast<int>(DzWorld::Action::Count) || GoodsId<1 || GoodsId>34) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now<NextTownUse) return;
    NextTownUse=Now+.15;

    for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){
        const bool Ok=It->Settlement.Apply(static_cast<DzWorld::Action>(CommandId),GoodsId,Inventory->Model,It->Stations());
        Inventory->SetNotice(Ok?TEXT("Settlement updated"):TEXT("Check station, costs and capacity"));
        return;
    }
}
/** Show queue, growth and role information using the replicated status. */
FString ASurvivalCharacter::TownText() const
{
    if(!bTownPanel || bInventoryOpen || !Inventory) return FString();
    static_assert(static_cast<int>(DzWorld::Action::Count)==13,"Check settlement action labels");
    static const TCHAR* Actions[]={TEXT("Deposit 1"),TEXT("Withdraw 1"),TEXT("Well: draw water"),
        TEXT("Workshop: 1 wood -> 2 boards"),TEXT("Hearth: egg + wood -> 2 food"),
        TEXT("Sow: 1 food"),TEXT("Water: 1 water"),TEXT("Harvest"),TEXT("Pen: hen for 2 food"),
        TEXT("Bed: recruit for 4 food"),TEXT("Task: 0 idle / 1 well / 2 field"),
        TEXT("Market: board -> 2 coins"),TEXT("Market: 3 coins -> food")};
    static const TCHAR* Seeds[]={TEXT("Wheat"),TEXT("Date"),TEXT("Taro")};
    FString Summary;
    for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){Summary=It->TownStatus;break;}
    const FString Goods=TownAction==static_cast<int>(DzWorld::Action::Sow)?
        FString(Seeds[(TownGoods-1)%3]):USurvivalInventoryComponent::ItemName(static_cast<ESurvivalItem>(TownGoods));
    return FString::Printf(TEXT("SETTLEMENT   F2 Close    F3 Action    F4 Goods    F7 Execute    F5 Save solo\n")
        TEXT("Build storage first. Shared stock.\n%s\n> %s    %s\n%s"),
        *Summary,Actions[TownAction],*Goods,*Inventory->GetNotice());
}
