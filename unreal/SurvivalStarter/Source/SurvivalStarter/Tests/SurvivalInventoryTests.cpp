#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "../SurvivalInventoryComponent.h"
#include "../SurvivalVitalsComponent.h"

/** Verifies stack limits, partial pickup, weight, and rejected operations. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalInventoryLimitsTest, "SurvivalStarter.Inventory.Limits", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalInventoryLimitsTest::RunTest(const FString& Parameters)
{
    using namespace SurvivalInventory;
    Model M;
    TestEqual(TEXT("Add 25 food"),M.Add(Item::Food,25),25);
    TestEqual(TEXT("Stack capped"),M.Get(0).Count,20);
    TestEqual(TEXT("Second stack"),M.Get(1).Count,5);
    TestEqual(TEXT("Partial heavy pickup"),M.Add(Item::Stone,100),15);
    TestEqual(TEXT("Weight"),M.Weight(),28750);
    TestEqual(TEXT("No more stone"),M.Add(Item::Stone,1),0);
    TestEqual(TEXT("Invalid item"),M.Add(Item::None,5),0);
    TestFalse(TEXT("Invalid removal"),M.Remove(0,21));
    TestTrue(TEXT("Valid removal"),M.Remove(0,20));
    TestEqual(TEXT("Cleared slot"),M.Get(0).Count,0);
    TestTrue(TEXT("Move"),M.Move(1,0));
    TestEqual(TEXT("Moved food"),M.Get(0).Count,5);
    const int32 Before=M.Weight();
    TestTrue(TEXT("Split stack"),M.Split(0));
    TestEqual(TEXT("Split original"),M.Get(0).Count,3);
    TestEqual(TEXT("Split destination"),M.Get(1).Count,2);
    TestEqual(TEXT("Split conserves weight"),M.Weight(),Before);
    return true;
}

/** Exercises pickup, use, move, remove (drop), and re-pickup through real UE components. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalInventoryLoopTest, "SurvivalStarter.Inventory.PickupUseDrop", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalInventoryLoopTest::RunTest(const FString& Parameters)
{
    // An unowned component must not consume resources without an authoritative world clock.
    auto* DetachedInv=NewObject<USurvivalInventoryComponent>();
    auto* DetachedVitals=NewObject<USurvivalVitalsComponent>();
    DetachedInv->AddItem(ESurvivalItem::Food,1);
    DetachedVitals->AdvanceVitals(240.f,false);
    TestFalse(TEXT("No meal without a world"),DetachedInv->UseItem(0,DetachedVitals));
    TestEqual(TEXT("Detached food preserved"),DetachedInv->GetSlot(0).Count,1);
    TestEqual(TEXT("Detached hunger unchanged"),DetachedVitals->GetVitals().Hunger,80.f);

    // Spawn a real owner in an isolated transient world; never weaken the runtime guard.
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    if(!TestNotNull(TEXT("Transient test world"),World)) return false;
    AActor* Owner=World->SpawnActor<AActor>();
    if(!TestNotNull(TEXT("Inventory owner"),Owner)) {
        World->DestroyWorld(false);
        return false;
    }
    auto* Inv=NewObject<USurvivalInventoryComponent>(Owner);
    auto* Vitals=NewObject<USurvivalVitalsComponent>(Owner);
    Owner->AddInstanceComponent(Inv);
    Owner->AddInstanceComponent(Vitals);
    Inv->RegisterComponent();
    Vitals->RegisterComponent();
    TestTrue(TEXT("Components use test world"),Inv->GetWorld()==World && Vitals->GetWorld()==World);
    TestEqual(TEXT("Pickup"),Inv->AddItem(ESurvivalItem::Food,2),2);
    TestFalse(TEXT("No waste at full"),Inv->UseItem(0,Vitals));
    Vitals->AdvanceVitals(240.f,false);
    TestTrue(TEXT("Eat"),Inv->UseItem(0,Vitals));
    TestEqual(TEXT("Restored"),Vitals->GetVitals().Hunger,100.f);
    TestEqual(TEXT("One remains"),Inv->GetSlot(0).Count,1);
    Vitals->AdvanceVitals(120.f,false);
    TestFalse(TEXT("Immediate second meal blocked by cooldown"),Inv->UseItem(0,Vitals));
    TestEqual(TEXT("Cooldown preserves food"),Inv->GetSlot(0).Count,1);
    TestEqual(TEXT("Cooldown preserves hunger"),Vitals->GetVitals().Hunger,90.f);
    TestTrue(TEXT("Move"),Inv->MoveItem(0,3));
    TestTrue(TEXT("Drop"),Inv->RemoveItem(3,1));
    TestEqual(TEXT("Pickup dropped"),Inv->AddItem(ESurvivalItem::Food,1),1);
    TestEqual(TEXT("No duplicated units"),Inv->GetSlot(0).Count,1);
    TestEqual(TEXT("Weight conserved"),Inv->GetWeight(),250);
    World->DestroyWorld(false);
    return true;
}
#endif
