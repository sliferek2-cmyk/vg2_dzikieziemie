#include "SurvivalClimateDirector.h"
#include "SurvivalClimateModel.h"
#include "SurvivalBuildActor.h"
#include "SurvivalCharacter.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

/** Configure weather time replication without changing character movement or saves. */
ASurvivalClimateDirector::ASurvivalClimateDirector()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    bAlwaysRelevant=true;
    SetNetUpdateFrequency(2.f);
}

/** Update only the server clock, preventing independent client weather timelines. */
void ASurvivalClimateDirector::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.f) return;
    const float SafeScale = FMath::Clamp(TimeScale, 0.f, 3600.f);
    ElapsedSeconds += DeltaSeconds * SafeScale;
    TownAccumulator+=DeltaSeconds;
    if(TownAccumulator<1.) return;
    const auto Sites=Stations();
    const auto View=GetClimate();
    const bool Wet=View.Weather==FName(TEXT("rain"));
    Settlement.Sky.Sky=Wet?SurvivalFire::Weather::Rain:View.Weather==FName(TEXT("snow"))?
        SurvivalFire::Weather::Snow:View.Weather==FName(TEXT("wind"))?SurvivalFire::Weather::Wind:SurvivalFire::Weather::Clear;
    Settlement.Sky.Night=View.bNight;
    Settlement.Sky.Frozen=View.Weather==FName(TEXT("snow"));
    while(TownAccumulator>=1.){Settlement.Tick(Sites,Wet);TownAccumulator-=1.;}
    // Reuse the same authoritative station snapshot for all active player quests.
    for(TActorIterator<ASurvivalCharacter> It(GetWorld());It;++It) It->ObserveSettlement(Settlement,Sites);
    const auto& T=Settlement;
    TownStatus=FString::Printf(TEXT("Storage %d   %d / 240 kg   Food %d   Water %d   Wood %d   Branches %d\n")
        TEXT("Workshop queue %d   Boards %d   Cooking %d   Eggs %d   Hens %d\n")
        TEXT("Crop %d   Growth %ds   Water %ds   Workers %d   Training %ds   Task %d   Coins %d"),
        Sites[SurvivalBuild::Piece::Storage],T.Mass()/1000,T.Stock[1],T.Stock[2],T.Stock[3],T.Stock[6],
        T.MillJobs,T.Boards,T.Meals,T.Eggs,T.Hens,T.Crop,T.Age,T.Water,T.Workers,T.Training,T.Role,T.Coins);
    const auto Flame=T.Fire.Read();
    TownStatus+=FString::Printf(TEXT("\nFire %.0f%%   Fuel %.0fs   Damp %.0f%%   Egg %.0f/20s"),
        Flame.Temperature,Flame.Seconds,Flame.Moisture,Flame.Cooked);
}

/** Replicate the authoritative time; weather is reconstructed on each client. */
void ASurvivalClimateDirector::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ASurvivalClimateDirector, ElapsedSeconds);
    DOREPLIFETIME(ASurvivalClimateDirector, TownStatus);
}

/** Expose the portable climate model to Blueprints and the Canvas HUD. */
FSurvivalClimateView ASurvivalClimateDirector::GetClimate() const
{
    const SurvivalClimate::Snapshot Snapshot = SurvivalClimate::At(ElapsedSeconds);
    FSurvivalClimateView View;
    View.Year = Snapshot.Year;
    View.DayOfYear = Snapshot.DayOfYear;
    View.DayOfSeason = Snapshot.DayOfSeason;
    View.Hour = static_cast<float>(Snapshot.Hour);
    View.bNight = Snapshot.Night;
    View.Season = FName(UTF8_TO_TCHAR(SurvivalClimate::SeasonId(Snapshot.CurrentSeason)));
    View.Weather = FName(UTF8_TO_TCHAR(SurvivalClimate::WeatherId(Snapshot.CurrentWeather)));
    const TCHAR* Modes[]={TEXT("auto"),TEXT("rain"),TEXT("snow"),TEXT("wind"),TEXT("sun")};
    if(DemoWeather>0 && DemoWeather<5) View.Weather=FName(Modes[DemoWeather]);
    return View;
}

/** Recount paid stations after building, demolition or restoration. */
DzWorld::Sites ASurvivalClimateDirector::Stations() const
{
    DzWorld::Sites Result;
    for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It)
        if(It->IsPlayerBuilt()) Result.Add(It->GetPiece());
    return Result;
}
