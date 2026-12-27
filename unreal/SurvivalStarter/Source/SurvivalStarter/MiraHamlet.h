#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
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
    void Follow(int K,int Step,int Ms,int Index,const FVector& Origin,const FVector& Viewer,float Dt);
private:
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Figure;
    TArray<FVector> Rest,RestNormals,Positions,Normals;
    TArray<double> Arms;
    double Clock=0,Delay=0,Blend=0;
};

UCLASS()
class SURVIVALSTARTER_API AMiraHamlet : public AActor
{
    GENERATED_BODY()
public:
    AMiraHamlet();
    void Open(int K,const FVector& Origin);
    void Refresh(int Step,int Ms,const FVector& Viewer,float Dt);
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    int Biome=0,State=-1;
    FVector Base=FVector::ZeroVector;
    UPROPERTY() TArray<TObjectPtr<AMiraResident>> Residents;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Details;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Hearth;
    UPROPERTY() TObjectPtr<class UStaticMesh> Cube;
    void Piece(double X,double Y,double Z,double W,double D,double H,const TCHAR* Mat,double Roll=0,bool Solid=false,bool Change=false);
    void Decorate(int Phase);
};
