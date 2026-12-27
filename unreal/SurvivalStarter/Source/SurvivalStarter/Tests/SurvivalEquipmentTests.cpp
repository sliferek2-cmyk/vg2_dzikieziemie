#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../SurvivalInventoryComponent.h"
#include "../SurvivalMovementModel.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalEquipmentTransaction,"Survival.Equipment.CraftingAndWear",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercises the real component adapter and portable movement gate. */
bool FSurvivalEquipmentTransaction::RunTest(const FString& Parameters)
{
    auto* Pack=NewObject<USurvivalInventoryComponent>();
    Pack->AddItem(ESurvivalItem::Bark,4);
    TestTrue(TEXT("Craft rope"),Pack->Craft(0));
    TestTrue(TEXT("Craft cap"),Pack->Craft(3));
    int32 Slot=-1; for(int32 I=0;I<SurvivalInventory::Slots;++I)
        if(Pack->GetSlot(I).Type==SurvivalInventory::Item::Cap) Slot=I;
    TestTrue(TEXT("Equip cap"),Pack->Equip(Slot));
    TestTrue(TEXT("Cap in head slot"),Pack->GetWorn(0)==ESurvivalItem::Cap);
    TestEqual(TEXT("Worn mass"),Pack->GetWornWeight(),150);
    TestTrue(TEXT("Unequip cap"),Pack->Unequip(0));
    TestTrue(TEXT("No duplicate unequip"),!Pack->Unequip(0));
    TestTrue(TEXT("Grant tools once"),Pack->GrantStarterTools());
    TestFalse(TEXT("Do not duplicate tools"),Pack->GrantStarterTools());
    const int32 Axe=static_cast<int32>(SurvivalEquipment::Slot::Axe);
    TestTrue(TEXT("Axe equipped"),Pack->GetWorn(Axe)==ESurvivalItem::StoneAxe);
    TestTrue(TEXT("Active visual reads equipped axe"),Pack->GetActiveVisualItem(-1,SurvivalHarvest::Tool::Axe)==ESurvivalItem::StoneAxe);
    TestTrue(TEXT("Axe returned"),Pack->Unequip(Axe));
    TestTrue(TEXT("Axe slot empty"),Pack->GetWorn(Axe)==ESurvivalItem::None);
    TestTrue(TEXT("Unequipped visual clears"),Pack->GetActiveVisualItem(-1,SurvivalHarvest::Tool::Axe)==ESurvivalItem::None);
    TestFalse(TEXT("Cannot regain free tools"),Pack->GrantStarterTools());
    for(int32 ID:{8,9,10,11,12,2,1}) {
        auto Recipe=SurvivalEquipment::Definition(ID);
        for(auto Ingredient:Recipe.Cost) if(Ingredient.Count)
            Pack->AddItem(static_cast<ESurvivalItem>(Ingredient.Type),Ingredient.Count);
        TestTrue(TEXT("Craft gear"),Pack->Craft(ID));
        int32 Index=-1;
        for(int32 I=0;I<SurvivalInventory::Slots;++I)
            if(Pack->GetSlot(I).Type==Recipe.Output) {Index=I;break;}
        TestTrue(TEXT("Equip gear"),Pack->Equip(Index));
        TestTrue(TEXT("Correct gear slot"),Pack->GetWorn(static_cast<int32>(SurvivalEquipment::EquipmentSlot(Recipe.Output)))==static_cast<ESurvivalItem>(Recipe.Output));
    }
    int32 Club=-1;
    for(int32 I=0;I<SurvivalInventory::Slots;++I)
        if(Pack->GetSlot(I).Type==SurvivalInventory::Item::WoodenClub) {Club=I;break;}
    TestTrue(TEXT("Equip second weapon"),Pack->EquipTo(Club,static_cast<int32>(SurvivalEquipment::Slot::BackupWeapon)));
    TestTrue(TEXT("Primary remains knife"),Pack->GetWorn(static_cast<int32>(SurvivalEquipment::Slot::Weapon))==ESurvivalItem::StoneKnife);
    TestTrue(TEXT("Secondary is club"),Pack->GetWorn(static_cast<int32>(SurvivalEquipment::Slot::BackupWeapon))==ESurvivalItem::WoodenClub);
    auto* Universal=NewObject<USurvivalInventoryComponent>();
    for(auto Type:{ESurvivalItem::StoneKnife,ESurvivalItem::WoodenClub,ESurvivalItem::WoodenSword,ESurvivalItem::StoneSpear,ESurvivalItem::HuntingBow,ESurvivalItem::BattleAxe,ESurvivalItem::WoodenStaff,ESurvivalItem::StoneMace,ESurvivalItem::Sling}) {
        TestEqual(TEXT("Add weapon"),Universal->AddItem(Type,1),1);
        for(auto Target:{SurvivalEquipment::Slot::Weapon,SurvivalEquipment::Slot::BackupWeapon}) {
            int32 Index=-1;
            for(int32 I=0;I<SurvivalInventory::Slots;++I)
                if(Universal->GetSlot(I).Type==static_cast<SurvivalInventory::Item>(Type)) {Index=I;break;}
            TestTrue(TEXT("Either weapon slot accepts type"),Universal->EquipTo(Index,static_cast<int32>(Target)));
            TestTrue(TEXT("Correct occupied weapon slot"),Universal->GetWorn(static_cast<int32>(Target))==Type);
            TestTrue(TEXT("Correct selected visual"),Universal->GetActiveVisualItem(static_cast<int32>(Target),SurvivalHarvest::Tool::Hands)==Type);
            TestTrue(TEXT("Return weapon"),Universal->Unequip(static_cast<int32>(Target)));
            TestTrue(TEXT("Returned weapon not rendered"),Universal->GetActiveVisualItem(static_cast<int32>(Target),SurvivalHarvest::Tool::Hands)==ESurvivalItem::None);
        }
    }
    TestFalse(TEXT("Tool is not combat weapon"),SurvivalEquipment::CanEquipInSlot(SurvivalInventory::Item::StoneAxe,SurvivalEquipment::Slot::Weapon));
    TestEqual(TEXT("Former last page is full"),SurvivalEquipment::PageRows(3),8);
    TestEqual(TEXT("Chain recipe visible"),SurvivalEquipment::RecipeAtRow(3,2),SurvivalEquipment::ChainRecipe);
    TestEqual(TEXT("Last page rows"),SurvivalEquipment::PageRows(5),5);
    TestEqual(TEXT("Hidden recipe not clickable"),SurvivalEquipment::RecipeAtRow(5,5),-1);
    for(int32 I=0;I<18;++I){
        const int32 Id=SurvivalEquipment::HarnessRecipe+I;
        TestEqual(TEXT("Harness recipe reachable"),SurvivalEquipment::RecipeAtRow(Id/8,Id%8),Id);
        const auto Part=SurvivalEquipment::Definition(Id).Output;
        TestTrue(TEXT("Matching tier and slot"),Part==SurvivalInventory::HarnessAt(I/6,I%6));
        TestTrue(TEXT("Gear slot accepts part"),SurvivalEquipment::CanEquipInSlot(Part,SurvivalEquipment::Slot(I%6)));
    }
    TestFalse(TEXT("Crouch prevents sprint"),SurvivalMovement::CanSprint(true,true,false,false,true,true));
    return true;
}
#endif
