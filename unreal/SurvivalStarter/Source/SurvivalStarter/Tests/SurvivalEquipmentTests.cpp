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
    TestFalse(TEXT("Crouch prevents sprint"),SurvivalMovement::CanSprint(true,true,false,false,true,true));
    return true;
}
#endif
