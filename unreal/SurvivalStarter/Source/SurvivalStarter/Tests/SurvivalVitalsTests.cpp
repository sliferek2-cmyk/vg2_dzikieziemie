#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
// Resolve the component header relative to this nested Tests directory.
#include "../SurvivalVitalsComponent.h"

/** Tests hunger, thirst, and stamina simulation independently of a world tick. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalDecayTest, "SurvivalStarter.Vitals.Decay", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalDecayTest::RunTest(const FString& Parameters)
{
    USurvivalVitalsComponent* C = NewObject<USurvivalVitalsComponent>();
    C->AdvanceVitals(24.f, true);
    const FSurvivalVitals V = C->GetVitals();
    TestEqual(TEXT("Hunger decays"), V.Hunger, 98.f);
    TestEqual(TEXT("Thirst decays"), V.Thirst, 97.f);
    TestEqual(TEXT("Sprint drains stamina"), V.Stamina, 0.f);
    return true;
}

/** Tests clamping and safe recovery for food and water. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalConsumeTest, "SurvivalStarter.Vitals.Consume", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalConsumeTest::RunTest(const FString& Parameters)
{
    USurvivalVitalsComponent* C = NewObject<USurvivalVitalsComponent>();
    C->AdvanceVitals(24.f, false);
    C->Consume(500.f, 500.f);
    TestEqual(TEXT("Food caps at 100"), C->GetVitals().Hunger, 100.f);
    TestEqual(TEXT("Water caps at 100"), C->GetVitals().Thirst, 100.f);
    return true;
}

/** Tests no negative health and rejects invalid negative damage. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalDamageTest, "SurvivalStarter.Vitals.Damage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalDamageTest::RunTest(const FString& Parameters)
{
    USurvivalVitalsComponent* C = NewObject<USurvivalVitalsComponent>();
    C->ApplySurvivalDamage(-10.f);
    TestEqual(TEXT("Negative damage ignored"), C->GetVitals().Health, 100.f);
    C->ApplySurvivalDamage(200.f);
    TestEqual(TEXT("Health never drops below zero"), C->GetVitals().Health, 0.f);
    return true;
}

/** Checks sprint eligibility at zero health or depleted stamina. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalSprintTest, "SurvivalStarter.Vitals.Sprint", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalSprintTest::RunTest(const FString& Parameters)
{
    USurvivalVitalsComponent* C = NewObject<USurvivalVitalsComponent>();
    TestTrue(TEXT("Sprinting starts allowed"), C->CanSprint());
    C->AdvanceVitals(8.f, true);
    TestFalse(TEXT("Depleted stamina blocks sprinting"), C->CanSprint());
    return true;
}

/** Checks an end-to-end loop through decay, restoration and further simulation. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalLoopTest, "SurvivalStarter.Integration.HungerAndWater", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalLoopTest::RunTest(const FString& Parameters)
{
    USurvivalVitalsComponent* C = NewObject<USurvivalVitalsComponent>();
    C->AdvanceVitals(1200.f, false);
    TestEqual(TEXT("Thirst reaches zero"), C->GetVitals().Thirst, 0.f);
    TestTrue(TEXT("Dehydration reduces health"), C->GetVitals().Health < 100.f);
    C->Consume(25.f, 40.f);
    TestEqual(TEXT("Recovery works"), C->GetVitals().Thirst, 40.f);
    return true;
}

/** A large time step may only damage the player after the first empty meter. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDzWaterBoundary,"SurvivalStarter.Vitals.WaterBoundary",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDzWaterBoundary::RunTest(const FString&)
{
    auto* C=NewObject<USurvivalVitalsComponent>();
    int32 Events=0;
    const auto Handle=C->OnVitalsUpdated.AddLambda([&Events](){++Events;});
    C->AdvanceVitals(801.f,false);
    C->OnVitalsUpdated.Remove(Handle);
    TestEqual(TEXT("Only one second without water"),C->GetVitals().Health,98.f);
    TestEqual(TEXT("One consistent resource event"),Events,1);
    auto* D=NewObject<USurvivalVitalsComponent>();
    D->AdvanceVitals(800.f,false);
    TestEqual(TEXT("No premature damage"),D->GetVitals().Health,100.f);
    D->AdvanceVitals(1.f,false);
    TestEqual(TEXT("Step size independent"),D->GetVitals().Health,C->GetVitals().Health);
    D->Consume(0.f,20.f);D->AdvanceVitals(1.f,false);
    TestEqual(TEXT("Water stops damage"),D->GetVitals().Health,98.f);
    return true;
}

/** Hunger can precede dehydration; simultaneous starvation must not double the rate. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDzFoodBoundary,"SurvivalStarter.Vitals.FoodBoundary",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDzFoodBoundary::RunTest(const FString&)
{
    auto* C=NewObject<USurvivalVitalsComponent>();
    C->HungerSecondsPerPoint=2.f; C->ThirstSecondsPerPoint=3.f;
    C->AdvanceVitals(202.f,false);
    TestEqual(TEXT("Hunger starts first"),C->GetVitals().Health,96.f);
    auto* D=NewObject<USurvivalVitalsComponent>();
    D->HungerSecondsPerPoint=8.f;D->AdvanceVitals(803.f,false);
    TestEqual(TEXT("Single damage rate"),D->GetVitals().Health,94.f);
    return true;
}
#endif
