#include "SurvivalCharacter.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalArt.h"
#include "MiraLayout.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace {
struct FStoneSet {
    ASurvivalSceneryActor* Owner;
    FVector Center;
    FVector Axis;
    FVector At(double X,double Y,double Z) const {
        FVector Q=Center+Axis*X+FVector(-Axis.Y,Axis.X,0)*Y-Owner->ValleyOrigin;
        Q.Z=MiraLand::Ground(Q.X,Q.Y)+Z;
        return Owner->ValleyOrigin+Q;
    }
    UStaticMeshComponent* Piece(double X,double Y,double Z,double A,double B,double C,const TCHAR* Mat,
                                 int Form=0,double Roll=0.,double Yaw=0.,bool Solid=false) const {
        auto* Component=NewObject<UStaticMeshComponent>(Owner);
        const TCHAR* Shape=Form==1?TEXT("/Engine/BasicShapes/Cylinder.Cylinder"):Form==2?TEXT("/Engine/BasicShapes/Sphere.Sphere"):TEXT("/Engine/BasicShapes/Cube.Cube");
        Component->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Shape));
        Component->SetCollisionProfileName(Solid?TEXT("BlockAll"):TEXT("NoCollision"));
        Component->SetCanEverAffectNavigation(false);
        Component->SetWorldLocationAndRotation(At(X,Y,Z),FRotator(0,Axis.Rotation().Yaw+Yaw,Roll));
        Component->SetWorldScale3D(FVector(A,B,C)*.01);
        SurvivalArt::Apply(*Component,Mat);Component->RegisterComponent();
        return Component;
    }
    void Light(double X,double Y,double Z,FColor Tint,float Intensity)const{
        auto* Lamp=NewObject<UPointLightComponent>(Owner);
        Lamp->SetWorldLocation(At(X,Y,Z));Lamp->SetLightColor(Tint);
        Lamp->SetAttenuationRadius(560.f);Lamp->SetIntensity(Intensity);Lamp->SetCastShadows(false);Lamp->RegisterComponent();
    }
};
}

void ASurvivalCharacter::MiraCave(int R,int G){
    const FStoneSet Set{Valley.Get(),MiraPoint(R,G),MiraLand::Forward(G)};
    // Inner tunnel, outer crag, portal rim and both end caps share edges and collide as one mesh.
    auto* Cave=NewObject<UProceduralMeshComponent>(Valley.Get());
    Cave->SetCollisionProfileName(TEXT("BlockAll"));
    Cave->bUseComplexAsSimpleCollision=true;
    Cave->SetCanEverAffectNavigation(false);
    Cave->SetWorldLocation(Set.Center);
    Cave->RegisterComponent();
    FRandomStream Noise(502+R*97+G);
    constexpr int Sections=11, Steps=14;
    FVector Core[Sections][Steps+1], Hill[Sections][Steps+1];
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<int32> Faces;
    auto Triangle=[&](FVector A,FVector B,FVector C,FVector Want){
        FVector Normal=((B-A)^(C-A)).GetSafeNormal();
        if(Normal.Dot(Want)<0){Swap(B,C);Normal=-Normal;}
        const int Base=P.Num();
        for(auto V:{A,B,C}){
            P.Add(V);N.Add(Normal);
            UV.Add(FMath::Abs(Normal.Z)>.69?FVector2D(V.X,V.Y)/235.:
                FMath::Abs(Normal.X)>FMath::Abs(Normal.Y)?FVector2D(V.Y,V.Z)/235.:FVector2D(V.X,V.Z)/235.);
        }
        Faces.Append({Base,Base+2,Base+1});
    };
    auto Quad=[&](FVector A,FVector B,FVector C,FVector D,FVector Want){
        Triangle(A,B,C,Want);Triangle(A,C,D,Want);
    };
    const FVector Side(-Set.Axis.Y,Set.Axis.X,0);
    for(int I=0;I<Sections;I++){
        double T=I/10., X=-720+T*975;
        for(int J=0;J<=Steps;J++){
            double A=UE_PI*J/Steps, H=FMath::Sin(A), L=FMath::Cos(A);
            double Flare=FMath::Clamp((T-.28)*2.,0.,1.);
            double W=186+115*Flare+Noise.FRandRange(-15.f,20.f);
            double Top=299+112*Flare+Noise.FRandRange(-18.f,31.f);
            bool Rim=J==0||J==Steps;
            Core[I][J]=Set.At(X+Noise.FRandRange(-19.f,19.f),W*L,Rim?-110.:Top*FMath::Sqrt(H))-Set.Center;
            double Bulge=FMath::Sin(T*2.7+.15);
            Hill[I][J]=Set.At(X+(T-.5)*208+Noise.FRandRange(-42.f,42.f),
                (398+160*Bulge+Noise.FRandRange(-41.f,44.f))*L,
                Rim?-176.:(484+228*Bulge+Noise.FRandRange(-52.f,65.f))*H)-Set.Center;
        }
    }
    const auto Back=Set.At(266,0,45)-Set.Center;
    const auto Tail=Set.At(585,0,-170)-Set.Center;
    for(int J=0;J<Steps;J++){
        double A=UE_PI*(J+.5)/Steps;
        FVector Out=Side*FMath::Cos(A)+FVector::UpVector*FMath::Sin(A);
        for(int I=1;I<Sections;I++){
            Quad(Core[I-1][J],Core[I][J],Core[I][J+1],Core[I-1][J+1],-Out);
            Quad(Hill[I-1][J],Hill[I][J],Hill[I][J+1],Hill[I-1][J+1],Out);
        }
        Quad(Core[0][J],Core[0][J+1],Hill[0][J+1],Hill[0][J],-Set.Axis);
        Triangle(Core[10][J],Core[10][J+1],Back,-Set.Axis);
        Triangle(Hill[10][J],Hill[10][J+1],Tail,Set.Axis);
    }
    Triangle(Core[10][0],Core[10][Steps],Back,-Set.Axis);
    Cave->CreateMeshSection(0,P,Faces,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),true);
    SurvivalArt::Apply(*Cave,TEXT("Stone"));
    Cave->ComponentTags.Add(TEXT("MiraCave"));
    for(int Sign:{-1,1}){
        Set.Piece(-704,Sign*154,118,28,28,327,TEXT("Timber"),0,Sign*3,0,true);
        for(int Z:{66,217})Set.Piece(-704,Sign*154,Z,32,32,13,TEXT("Forged"));
        for(int H=0;H<6;H++){
            double X=-512+H*125., Y=Sign*(H<2?152:216);
            Set.Piece(X,Y,23,Noise.FRandRange(44,100),63,Noise.FRandRange(40,145),TEXT("Stone"),2,Noise.FRandRange(-25,25));
        }
    }
    Set.Piece(-704,0,252,44,358,37,TEXT("Timber"),0,0,0,true);
    for(int I=0;I<G;I++)Set.Piece(-728,(I-(G-1)*.5)*16,252,6,6,27,TEXT("Brass"));
    const FColor Shades[]={FColor::White,FColor(125,215,255),FColor(255,155,60),FColor(255,212,90),FColor(80,175,255)};
    // Rubble and broken strata at the mouth, with the center aisle kept clear.
    for(int Sign:{-1,1}) for(int J=0;J<6;J++){
        const double L=232+J*58;
        Set.Piece(-769-Noise.FRandRange(10,53),Sign*L,10,140,110,Noise.FRandRange(85,240),TEXT("Stone"),2,Noise.FRandRange(-24,24));
    }
    for(int J=0;J<8;++J){
        double X=-589+J*85, Y=(J%2?1:-1)*Noise.FRandRange(125,155);
        if(G==2)Set.Piece(X,Y,260,16,21,Noise.FRandRange(90,198),TEXT("Timber"),1,Noise.FRandRange(-16,16));
        if(G==3)Set.Piece(X,Y,215,22,18,Noise.FRandRange(54,120),TEXT("Brass"),0,Noise.FRandRange(-25,25));
        if(G==4)Set.Piece(X,Y,240,26,24,Noise.FRandRange(70,160),TEXT("Steel"),2,Noise.FRandRange(-8,8));
    }
    Set.Light(-590,0,194,Shades[G],3400);
    Set.Light(12,-52,185,Shades[G],5100);
    // A readable rolled parchment over a stone lectern, and a bowl of embers.
    Set.Piece(119,0,39,73,109,91,TEXT("StoneWall"),0,0,0,true);
    Set.Piece(119,0,88,88,126,11,TEXT("Stone"));
    const bool PrologueScroll=R==0&&G>=2;
    if(!PrologueScroll||Mira.Prologue<=(G==2?0:G==3?6:10)){
        auto Scroll=[&](UStaticMeshComponent* Part){
            if(PrologueScroll) Part->ComponentTags.Add(FName(*FString::Printf(TEXT("MiraScroll%d"),G)));
        };
        Scroll(Set.Piece(115,0,98,57,79,6,TEXT("Bark")));
        for(int Sign:{-1,1})Scroll(Set.Piece(115,Sign*36,101,12,12,63,TEXT("Brass"),1,90,90));
        Scroll(Set.Piece(112,0,104,19,19,5,TEXT("Berry"),1));
    }
    Set.Piece(43,-127,53,21,21,115,TEXT("Forged"),1);
    Set.Piece(43,-127,109,64,64,21,TEXT("Forged"),1);
    for(int I=0;I<5;I++) Set.Piece(43+Noise.FRandRange(-9,9),-141+7*I,129,15,12,Noise.FRandRange(19,54),TEXT("Brass"),2);
    Set.Light(37,-117,144,FColor(255,114,27),1900);
}

void ASurvivalCharacter::MiraStation(int R,int G){
    FStoneSet Set{Valley.Get(),MiraPoint(R,G),FVector::ForwardVector};
    if(G==18){
        for(int X:{-33,33})for(int Y:{-91,91})
            Set.Piece(X,Y,33,16,16,119,TEXT("Timber"));
        Set.Piece(0,0,87,105,218,14,TEXT("Timber"),0,0,0,true);
        Set.Piece(0,55,100,44,74,14,TEXT("Forged"));
        Set.Piece(0,55,117,30,34,27,TEXT("Steel"));
        Set.Piece(0,56,131,34,84,13,TEXT("Forged"));
        Set.Piece(0,-51,98,16,81,12,TEXT("Timber"),0,0,28);
        Set.Piece(16,-79,105,39,21,24,TEXT("Steel"),0,0,28);
        Set.Piece(28,92,155,8,8,147,TEXT("Timber"));
        Set.Piece(28,92,236,36,36,48,TEXT("Brass"),1);
        Set.Light(0,56,220,FColor(255,168,77),3200);
        return;
    }
    int K=G-10,N=8*R+K;
    static const TCHAR* Mat[]={TEXT("Steel"),TEXT("Brass"),TEXT("Bark"),TEXT("Timber"),TEXT("Grass"),TEXT("Berry"),TEXT("Brass"),TEXT("Stone")};
    Set.Piece(48,35,63,12,12,170,TEXT("Timber"));
    Set.Piece(48,54,132,7,48,32,TEXT("Brass"));
    for(int I=0;I<4;++I){
        double X=(I%2)*41-20,Y=I<2?-25:21;
        if(K==3) MiraPiles[N][I]=Set.Piece(X,Y,22,32,32,103,Mat[K],1,90,0);
        else if(K==4||K==5){
            Set.Piece(X,Y,15,38,34,52,TEXT("Leaves"),2);
            MiraPiles[N][I]=Set.Piece(X-6,Y,38,23,23,21,Mat[K],2);
        }else MiraPiles[N][I]=Set.Piece(X,Y,16,57,52,34+12*(I%3),Mat[K],2,10*I);
    }
    MiraUpdatePile(N);
}
void ASurvivalCharacter::MiraUpdatePile(int N){
    for(int I=0;I<4;++I) if(auto* Part=MiraPiles[N][I].Get())
        Part->SetVisibility(Mira.Harvested[N]<8-2*I);
}
