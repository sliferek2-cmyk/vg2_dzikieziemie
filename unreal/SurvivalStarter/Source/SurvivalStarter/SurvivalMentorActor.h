#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalMentorTour.h"
#include "SurvivalMentorActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;

/** Story guide with a bounded local route in the solo valley. */
UCLASS()
class SURVIVALSTARTER_API ASurvivalMentorActor : public AActor
{
    GENERATED_BODY()
public:
    /** Create the guide and the two visibility trace targets. */
    ASurvivalMentorActor();
    void StartTour(const FVector& Origin,const FVector& Forward,const FVector& Right,bool House);
    void Respond(){ Tour.Greet(); }
protected:
    /** Build the clothed avatar once when its material is available. */
    virtual void BeginPlay() override;
    /** Follow the path or attend to the player. */
    virtual void Tick(float DeltaSeconds) override;
private:
    SurvivalMentor::Tour Tour;
    FVector Trail[5]{};
    TWeakObjectPtr<class ASurvivalClimateDirector> Climate;
    double TreeYaw=0.,Walk=0.,Hello=0.,Lean=0.,PoseDelay=0.,ClimateDelay=0.;
    bool bRoams=false,bShort=false;
    TArray<double> Arms;
    TArray<FVector> Rest,RestNormals,Positions,Normals;
    bool TryStep(FVector Site,const APawn* Player);
    void Animate(double Dt,bool Moving,double Range);
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Avatar;
};
