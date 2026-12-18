#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../SurvivalRuinModel.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalRuinLibraryTest,"Survival.Ruins.LibraryGeometry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** Exercise the shared generator used by the placeable actor on all six variants. */
bool FSurvivalRuinLibraryTest::RunTest(const FString& Parameters)
{
    using namespace DzRuin;
    for(int I=0;I<static_cast<int>(Kind::Count);++I)
    {
        const auto K=static_cast<Kind>(I);
        const auto L=Build(K,23),Repeat=Build(K,23);
        TestTrue(TEXT("Non-empty bounded geometry"),!L.Parts.empty() && L.Parts.size()<400);
        TestEqual(TEXT("Deterministic part count"),static_cast<int32>(L.Parts.size()),static_cast<int32>(Repeat.Parts.size()));
        int Entrances=0,Caches=0;
        for(const auto& A:L.Anchors)
        {
            if(A.Type==AnchorType::Cache) ++Caches;
            if(A.Type==AnchorType::Entrance)
            {
                ++Entrances;
                for(const auto& B:L.Parts)
                    TestFalse(TEXT("Entrance standing clearance"),
                        Contains(B,{A.Position.X+80,A.Position.Y,A.Position.Z+180}));
            }
        }
        TestEqual(TEXT("One entrance"),Entrances,1);
        TestTrue(TEXT("Cache marker exists"),Caches>0);
    }
    return true;
}
#endif
