#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MiraEscort.h"
#include "MiraHamlet.generated.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;

UCLASS()
class SURVIVALSTARTER_API AMiraResident : public AActor
{
    GENERATED_BODY()
public:
    AMiraResident();
    void Dress(int K,int Index);
    TWeakObjectPtr<UStaticMeshComponent> Spear,Tip;
    void StandWatch(FVector Site,double Yaw,float Dt,double Swing);
    void Follow(int K,int Step,int Ms,int Index,const FVector& Origin,const FVector& Viewer,float Dt,const MiraRoad::Journey& J,bool Afraid);
private:
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Figure;
    TArray<FVector> Rest,RestNormals,Positions,Normals;
    TArray<double> Arms;
    double Clock=0,Delay=0,Blend=0,Travelled=0;
};

UCLASS()
class SURVIVALSTARTER_API AMiraHamlet : public AActor
{
    GENERATED_BODY()
public:
    AMiraHamlet();
    void Open(int K,const FVector& Origin);
    void Guide(MiraRoad::Journey& J,int Step,int& Ms,int Delta,const FVector& Viewer,const TArray<FVector>& Threats,int& Alert);
    void Refresh(int Step,int Ms,const FVector& Viewer,float Dt,const MiraRoad::Journey& J,bool Afraid,bool Litter);
    bool MedicReady()const{return HasClinic&&Staff.Num()>0&&IsValid(Staff[0].Get());}
    TWeakObjectPtr<class ASurvivalBrood> Raider;
    void DispatchMedic(MiraRoad::Journey& J,int Step,int Delta);
    int RaidRetryMs=0;
    void ResetRoute(){MedicPlan=RetryMs=0;for(int& T:Replan)T=0;}
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    TWeakObjectPtr<AMiraResident> Herbalist;
    // Field route is transient. Coordinates and contract progress are saved on the journey.
    void GuideHerbalist(MiraRoad::Journey& J,int Step,int Delta,FVector Viewer,const TArray<FVector>& Threats);
    int HerbPlan=0,HerbPhase=-1;
    MiraRoad::XY HerbWaypoint{};
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GardenPlants;
    int WardView=0,WorksView=-1;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GardenWorks;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> HerbLitter;
    bool RescueHerb=false;
    int RescuePlan=0,Responder=-1;
    MiraRoad::XY RescueWaypoint{};
    // Move one ground guard to the casualty, then back to the ward.
    void RescueWorker(MiraRoad::Journey& J,int Step,int I,int Delta);
    int Biome=0,State=-1,Graves=0,FortState=-1;
    bool HasClinic=false,Restored=false;
    void ShowMedic(const MiraRoad::Journey& J,float Dt);
    TWeakObjectPtr<AMiraResident> FieldWorker;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> MedicKit;
    MiraRoad::XY MedicWaypoint{};
    int MedicPlan=0,RetryMs=0,Skipped=-1,MedicMode=-2;
    bool MedicBlocked=false;
    UPROPERTY() TArray<TObjectPtr<AMiraResident>> Staff;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> StretcherParts;
    friend class ASurvivalCharacter;
    AMiraResident* PlaceResident(int Style,double X,double Y,double Lift=0);
    void Arm(AMiraResident* Person,bool Bow,const MiraRoad::Defender& Gear);
    TWeakObjectPtr<AMiraResident> Watchmen[3],Patients[3];
    int Recovery[3]{},Route[2]{0,2};
    TWeakObjectPtr<ASurvivalBrood> ShotTarget;
    TWeakObjectPtr<UStaticMeshComponent> Shaft;
    FVector ShotStart=FVector::ZeroVector,ShotVelocity=FVector::ZeroVector;
    double Flight=0,FlightEnd=0;
    MiraRoad::XY Waypoint[3]{};
    int Replan[3]{};
    bool Stalled[3]{};
    FVector Base=FVector::ZeroVector;
    UPROPERTY() TArray<TObjectPtr<AMiraResident>> Residents;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Details;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Hearth;
    UPROPERTY() TObjectPtr<class UPointLightComponent> TrapLight;
    float TrapFlash=0.f;
    UPROPERTY() TObjectPtr<class UStaticMesh> Cube;
    void Piece(double X,double Y,double Z,double W,double D,double H,const TCHAR* Mat,double Roll=0,bool Solid=false,bool Change=false);
    void Decorate(int Phase,const MiraRoad::Journey& J);
};
