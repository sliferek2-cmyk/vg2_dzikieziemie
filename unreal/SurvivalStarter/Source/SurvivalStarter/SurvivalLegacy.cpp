#include "SurvivalCharacter.h"
#include "Engine/World.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalHarvestActor.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace DzLegacy {
using Json=TSharedPtr<FJsonObject>;
/** Fetch an optional object without coercing missing keys to strings. */
static Json Child(const Json& Parent,const TCHAR* Key){
    const Json* Value=nullptr;
    if(Parent && Parent->TryGetObjectField(Key,Value) && Value) return *Value;
    return nullptr;
}
/** Bound each imported value before arithmetic. */
static int Number(const Json& Obj,const TCHAR* Key,int Default,int Max){
    double Value=0;
    if(!Obj || !Obj->TryGetNumberField(Key,Value) || !FMath::IsFinite(Value) || Value<0 || Value>Max) return Default;
    return static_cast<int>(Value);
}
/** Convert the subset shared with the old pack and warehouse. Keep overflow out of the backpack. */
static bool Items(const Json& Obj,DzWorld::Snapshot& State,bool Personal){
    const TCHAR* Keys[]={TEXT(""),TEXT("food"),TEXT("water"),TEXT("wood"),TEXT("stone"),
        TEXT("bark"),TEXT("stick"),TEXT("iron_ore"),TEXT("copper_ore"),TEXT("rope")};
    auto& Town=State.Village;
    for(int I=1;I<=9;++I){
        int N=Number(Obj,Keys[I],0,5000);
        if(Personal) N-=State.Pack.Add(static_cast<SurvivalInventory::Item>(I),N);
        Town.Stock[I]+=N;
        if(Town.Stock[I]>5000) return false;
    }
    Town.Coins+=Number(Obj,TEXT("coin"),0,1000000);
    Town.Eggs+=Number(Obj,TEXT("egg"),0,4000);
    return Town.Coins<=1000000 && Town.Eggs<=4000 && Town.Mass()<=DzWorld::Limit;
}
/** Reproject the 36 by 26 map around the old spawn and sample local terrain. */
static bool Ground(UWorld* World,const FVector& Origin,double X,double Y,FVector& Result){
    const FVector P=Origin+FVector((X-17)*200,(Y-13)*200,0);
    FHitResult Hit;
    if(!World->LineTraceSingleByChannel(Hit,P+FVector(0,0,500),P-FVector(0,0,1500),ECC_WorldStatic) || Hit.ImpactNormal.Z<.65) return false;
    Result=Hit.ImpactPoint;return true;
}
/** Reconstruct compatible structural layers and combine storage exactly once. */
static bool Cells(UWorld* World,const FVector& Origin,const Json& CellsJson,DzWorld::Snapshot& State){
    using SurvivalBuild::Piece;
    static const TCHAR* Names[]={TEXT("floor"),TEXT("wall"),TEXT("fence"),TEXT("stonewall"),TEXT("door"),TEXT("roof"),
        TEXT("field"),TEXT("storage"),TEXT("bed"),TEXT("well"),TEXT("market"),TEXT("workshop"),TEXT("pen"),TEXT("campfire")};
    for(int X=0;X<36;++X) for(int Y=0;Y<26;++Y){
        const auto Cell=Child(CellsJson,*FString::Printf(TEXT("%d,%d"),X,Y));
        if(!Cell) continue;
        FString Kind;
        Cell->TryGetStringField(TEXT("structure"),Kind);
        bool Floor=false,Roof=false;
        Cell->TryGetBoolField(TEXT("floor"),Floor);
        Cell->TryGetBoolField(TEXT("roof"),Roof);
        if(Kind==TEXT("storage") && !Items(Child(Cell,TEXT("inventory")),State,false)) return false;
        for(int I=0;I<static_cast<int>(Piece::Count);++I){
            const auto Type=static_cast<Piece>(I);
            if(Kind!=Names[I] && !(Type==Piece::Floor && Floor) && !(Type==Piece::Roof && Roof)) continue;
            FVector P;
            if(!Ground(World,Origin,X,Y,P)) return false;
            const double Height=SurvivalBuild::Definition(Type).Height;
            DzWorld::Record R;R.Type=I;
            P.Z+=1.+Height*.5+(Type==Piece::Roof?222.:0.)+(Floor && Type!=Piece::Floor?20.:0.);
            R.At={FMath::RoundToInt32(P.X),FMath::RoundToInt32(P.Y),FMath::RoundToInt32(P.Z),90*Number(Cell,TEXT("rot"),0,3)};
            State.Objects[0].push_back(R);
        }
    }
    return true;
}
/** Load one local survival export, leaving the original and the native slots untouched. */
static bool Convert(UWorld* World,const FVector& Origin,DzWorld::Snapshot& State){
    const FString File=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("DzikieZiemie.json"));
    const int64 Size=IFileManager::Get().FileSize(*File);
    FString Raw;
    if(Size<=0 || Size>8*1024*1024 || !FFileHelper::LoadFileToString(Raw,*File)) return false;
    Json Root;
    const auto Reader=TJsonReaderFactory<>::Create(Raw);
    if(!FJsonSerializer::Deserialize(Reader,Root) || Number(Root,TEXT("version"),0,5)!=5) return false;
    const auto Local=Child(Child(Root,TEXT("players")),TEXT("local"));
    const auto CellsJson=Child(Root,TEXT("cells"));
    const auto Pack=Child(Local,TEXT("pack"));
    if(!Local || !CellsJson || !Pack || !Items(Pack,State,true) || !Cells(World,Origin,CellsJson,State)) return false;
    State.Seconds=Number(Root,TEXT("time"),0,1000000000);
    State.Bars[0]=100000;State.Bars[1]=1000*Number(Local,TEXT("hunger"),100,100);
    State.Bars[2]=1000*Number(Local,TEXT("thirst"),100,100);State.Bars[3]=1000*Number(Local,TEXT("energy"),100,100);
    FVector P=Origin;
    const int X=Number(Local,TEXT("x"),17,35),Y=Number(Local,TEXT("y"),13,25);
    if((X!=17 || Y!=13) && Ground(World,Origin,X,Y,P)) P.Z+=100.;
    State.Player={FMath::RoundToInt32(P.X),FMath::RoundToInt32(P.Y),FMath::RoundToInt32(P.Z),0};
    State.Story.Begin();State.Gear.GrantStarterTools();
    return true;
}
}
/** User-initiated preview import. Only a later F5 saves this session. */
void ASurvivalCharacter::ImportLegacy(){
    if(!bStartingStyle || GetNetMode()!=NM_Standalone || !Inventory) return;
    DzWorld::Snapshot State;
    if(!DzLegacy::Convert(GetWorld(),GetActorLocation(),State)){
        Inventory->SetNotice(TEXT("Import failed: check Saved/DzikieZiemie.json, version 5, terrain and capacity"));return;
    }
    State.Look=Appearance;
    for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It){
        const FVector P=It->GetActorLocation();
        DzWorld::Record R;
        R.At={FMath::RoundToInt32(P.X),FMath::RoundToInt32(P.Y),FMath::RoundToInt32(P.Z),0};
        R.Node=It->Model;State.Objects[2].push_back(R);
    }
    DzWorld::Stream Check;
    if(State.Save(Check)) ApplyCheckpoint(State);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDzLegacyFields,"Survival.Legacy.Fields",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
/** Check the local player subset, capacity overflow and duplicate currency handling. */
bool FDzLegacyFields::RunTest(const FString&){
    const FString Raw=TEXT("{\"version\":5,\"players\":{\"local\":{\"pack\":{\"wood\":31,\"coin\":5,\"egg\":2}}}}");
    const auto Reader=TJsonReaderFactory<>::Create(Raw);
    DzLegacy::Json Root;
    if(!FJsonSerializer::Deserialize(Reader,Root)) return false;
    TestEqual(TEXT("schema"),DzLegacy::Number(Root,TEXT("version"),0,5),5);
    TestEqual(TEXT("bound"),DzLegacy::Number(Root,TEXT("version"),0,4),0);
    const auto Pack=DzLegacy::Child(DzLegacy::Child(DzLegacy::Child(Root,TEXT("players")),TEXT("local")),TEXT("pack"));
    DzWorld::Snapshot State;
    TestTrue(TEXT("load"),DzLegacy::Items(Pack,State,true));
    TestEqual(TEXT("pack"),State.Pack.Count(SurvivalInventory::Item::Wood),30);
    TestEqual(TEXT("surplus"),State.Village.Stock[3],1);
    TestEqual(TEXT("coins"),State.Village.Coins,5);
    TestEqual(TEXT("eggs"),State.Village.Eggs,2);
    return true;
}
#endif
