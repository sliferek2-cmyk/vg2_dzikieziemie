#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "../SurvivalCameraZoom.h"
#include <limits>

/** Checks bounded zoom distances and safe handling of invalid input. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalZoomBoundsTest, "SurvivalStarter.Camera.ZoomBounds", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalZoomBoundsTest::RunTest(const FString& Parameters)
{
    using namespace SurvivalCameraZoom;
    TestEqual(TEXT("Wheel up zooms in"), ApplyWheel(DefaultDistance, 1.f), 280.f);
    TestEqual(TEXT("Wheel down zooms out"), ApplyWheel(DefaultDistance, -1.f), 400.f);
    TestEqual(TEXT("Minimum"), ApplyWheel(DefaultDistance, 100.f), MinDistance);
    TestEqual(TEXT("Maximum"), ApplyWheel(DefaultDistance, -100.f), MaxDistance);
    TestEqual(TEXT("No input"), ApplyWheel(DefaultDistance, 0.f), DefaultDistance);
    TestEqual(TEXT("Invalid distance"), ClampDistance(std::numeric_limits<float>::quiet_NaN()), DefaultDistance);
    TestEqual(TEXT("Invalid wheel"), ApplyWheel(DefaultDistance, std::numeric_limits<float>::infinity()), DefaultDistance);
    return true;
}

/** Exercises interpolation, repeated input, reversal, and frame-time independence. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalZoomMotionTest, "SurvivalStarter.Camera.ZoomMotion", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSurvivalZoomMotionTest::RunTest(const FString& Parameters)
{
    using namespace SurvivalCameraZoom;
    float Target = ApplyWheel(DefaultDistance, -1.f);
    float Current = Advance(DefaultDistance, Target, 0.016f);
    TestTrue(TEXT("Smooth motion"), Current > DefaultDistance && Current < Target);
    TestEqual(TEXT("Zero delta"), Advance(Current, Target, 0.f), Current);
    TestEqual(TEXT("Negative delta"), Advance(Current, Target, -1.f), Current);
    const float TwoFrames = Advance(Advance(DefaultDistance, Target, 0.016f), Target, 0.016f);
    TestTrue(TEXT("Frame independence"), FMath::IsNearlyEqual(TwoFrames, Advance(DefaultDistance, Target, 0.032f), 0.001f));
    for (int32 I = 0; I < 120; ++I) Current = Advance(Current, Target, 0.016f);
    TestTrue(TEXT("Converges"), FMath::IsNearlyEqual(Current, Target, 0.1f));
    Target = ApplyWheel(Target, 3.f);
    TestTrue(TEXT("Direction reverses"), Advance(Current, Target, 0.016f) < Current);
    return true;
}

#endif
