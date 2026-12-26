#include "SurvivalSceneryActor.h"
#include "SurvivalArt.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/DirectionalLight.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace DzRidges {
using V=FVector;
struct Skyline {
    TArray<V> P,N;
    TArray<FColor> Ink;
    TArray<int32> Edges;
    static FColor Paint(V C){
        return FColor(uint8(FMath::Clamp(C.X,0.,255.)),uint8(FMath::Clamp(C.Y,0.,255.)),uint8(FMath::Clamp(C.Z,0.,255.)));
    }
    void Face(V A,V B,V C,V Tint,int Belt){
        const int I=P.Num();
        auto Normal=V::CrossProduct(B-A,C-A).GetSafeNormal();
        if((Normal.X*A.X+Normal.Y*A.Y)>0){Swap(B,C);Normal=-Normal;}
        Edges.Append({I,I+2,I+1});
        const V Shade=Tint*FMath::Clamp(.80+.23*Normal.Y+.16*Normal.Z,.45,1.15);
        for(const V& Q:{A,B,C}){
            const double Snow=Belt==0?0.:FMath::SmoothStep(12200.,15900.,Q.Z+1410.*FMath::Sin(Q.X*.00066)+2000.*Normal.Z);
            const double Mist=1.-FMath::SmoothStep(1100.,9500.,Q.Z);
            Ink.Add(Paint(FMath::Lerp(Shade+V(12,13,16)*Mist,V(172,197,213)*FMath::Clamp(.80+.44*Normal.Y+.18*Normal.Z,.45,1.12),Snow)));
            P.Add(Q);N.Add(Normal);
        }
    }
    // Three closed belts outside the playable square. Shared grid samples keep every seam watertight.
    void Range(int Belt){
        constexpr int Seg=288,Steps=7;
        V Last[Steps+1]{},First[Steps+1]{};
        const V Tints[]={V(12,32,34),V(24,44,65),V(56,76,101)};
        FRandomStream R(3403+Belt*953);
        for(int I=0;I<=Seg;++I){
            const double A=2.*PI*I/Seg;
            const double T=A+.73*Belt;
            const double Ridge=.55+.19*FMath::Cos(T*9+.5)+.185*FMath::Sin(17*T)+.105*FMath::Cos(31*T)+R.FRandRange(-.09f,.09f);
            const double Summit=(Belt==0?7600.:Belt==1?16600.:29500.)*FMath::Max(.16,Ridge);
            const double Rib=R.FRandRange(-1450.f,1450.f)+2050.*FMath::Sin(T*22.);
            V ThisRow[Steps+1];
            for(int J=0;J<=Steps;++J){
                const double F=double(J)/Steps;
                const double Theta=A+.008*FMath::Sin(5*T+F*4);
                const double Radius=79000.+Belt*24200.+Rib+F*15400.+R.FRandRange(-490.f,490.f);
                const double Z=-3200.+F*(Summit+3200.)+R.FRandRange(-340.f,340.f);
                ThisRow[J]=I==Seg?First[J]:V(Radius*FMath::Cos(Theta),Radius*FMath::Sin(Theta),Z);
                if(!I)First[J]=ThisRow[J];
                if(I && J){
                    Face(Last[J-1],Last[J],ThisRow[J],Tints[Belt],Belt);
                    Face(Last[J-1],ThisRow[J],ThisRow[J-1],Tints[Belt],Belt);
                }
            }
            for(int J=0;J<=Steps;++J)Last[J]=ThisRow[J];
        }
    }
};
}

#include "SurvivalBiomes.h"
#include "SurvivalValleyModel.h"

namespace DzRidges {
// A 50 cm subdivision of the actual 4 m terrain. The diagonal stays identical to the collision grid.
struct Skin {
    struct Sample {V Point; double Mask; V Col;};
    TArray<V> P,N;
    TArray<FColor> Ink;
    TArray<int32> Edges;
    static double Field(double X,double Y,double L){
        return .43*FMath::Sin(X/L+.88*FMath::Sin(Y/(1.3*L)))+.32*FMath::Cos((Y-.2*X)/(.74*L))+.25*FMath::Sin((Y+.86*X)/(.51*L));
    }
    static Sample At(int K,double X,double Y){
        static const V Bed[]={V(28,16,5),V(6,15,10),V(107,145,174),V(16,10,14),V(13,25,5),V(6,15,5),V(37,20,6),V(28,11,7),V(16,35,46),V(6,5,7)};
        static const V Crest[]={V(66,33,6),V(13,31,15),V(202,224,233),V(32,18,26),V(26,42,6),V(16,30,7),V(75,41,12),V(54,16,10),V(52,108,120),V(23,18,17)};
        static const double Coverage[]={-.21,-.03,.47,-.15,-.14,-.12,.025,-.29,.17,.34};
        const double Big=Field(X,Y,547),Med=Field(Y,X,183),Fine=Field(X,Y,64);
        const double Edge=DzHabitat::Cover(K,X,Y);
        const double D=std::min(std::abs(X),std::abs(Y));
        const double Mix=FMath::Clamp(.34+.22*Big+.38*Med+.48*Fine,0.,1.);
        const double Cut=Coverage[K]+Big*.50+Med*.38+Fine*.29+.08*Field(X,Y,21)-1.8*(1.-Edge)-1.4*(1.-DzValley::Smooth((D-390.)/340.));
        const double Loft=1.6+FMath::Max(0.,Cut)*(K==2?10.:2.);
        const double Fleck=FMath::Frac(FMath::Abs(FMath::Sin(12.54*X+55.19*Y)*15982.79));
        const double Strength=K==2?.09:.44;
        const double Detail=(Fleck-.5)*Strength;
        const V C=FMath::Lerp(V(20,18,7),FMath::Lerp(Bed[K],Crest[K],Mix)*(1.+Detail),
            DzValley::Smooth(Cut/(K==2?.10:.29)));
        return {V(X,Y,DzValley::SurfaceZ(X,Y)+Loft),Cut,C};
    }
    // Clip the margins to an interpolated contour to avoid stair steps.
    void Triangle(const Sample& A,const Sample& B,const Sample& C){
        if(A.Mask<=0 && B.Mask<=0 && C.Mask<=0)return;
        const Sample* Corners[]={&A,&B,&C};
        const V Normal=V::CrossProduct(C.Point-A.Point,B.Point-A.Point).GetSafeNormal();
        const int Base=P.Num();
        for(int I=0;I<3;++I){
            const auto& U=*Corners[I];const auto& W=*Corners[(I+1)%3];
            if(U.Mask>0){P.Add(U.Point);N.Add(Normal);Ink.Add(Skyline::Paint(U.Col));}
            if((U.Mask>0)!=(W.Mask>0)){
                const double T=U.Mask/(U.Mask-W.Mask);
                P.Add(FMath::Lerp(U.Point,W.Point,T));N.Add(Normal);
                Ink.Add(Skyline::Paint(FMath::Lerp(V(18,14,6),FMath::Lerp(U.Col,W.Col,T),.26)));
            }
        }
        Edges.Append({Base,Base+1,Base+2});
        if(P.Num()==Base+4)Edges.Append({Base,Base+2,Base+3});
    }
    // Hand-sized, paired details use the same local slope as the surface.
    void Litter(int K,const Sample& A,const Sample& B,const Sample& C,FRandomStream& Random){
        if(A.Mask<.03 || B.Mask<.03 || C.Mask<.03 || Random.FRand()>.58f)return;
        const V X=B.Point-A.Point,Y=C.Point-A.Point;
        const V Up=V::CrossProduct(Y,X).GetSafeNormal();
        const int Count=K==0 || K==7?4:2;
        for(int I=0;I<Count;++I){
            const double T=Random.FRandRange(.17f,.72f);
            const double U=Random.FRandRange(.15f,.90f-T);
            const double Spin=Random.FRand()*6.283;
            const V V0=A.Point+X*T+Y*U+Up*.44;
            V Axis=(X*FMath::Cos(Spin)+Y*FMath::Sin(Spin)).GetSafeNormal();
            const V Side=V::CrossProduct(Up,Axis);
            const double L=Random.FRandRange(2.6f,7.8f);
            const double W=L*Random.FRandRange(.18f,.61f);
            const int Q=P.Num();
            const V V1=V0-Side*W,V2=V0+Axis*L+Up*.6,V3=V0+Side*W,V4=V0-Axis*L*.77;
            const V Hue=K==0?V(131,60,8):K==7?V(128,12,23):K==9?V(36,24,17):B.Col;
            V C0=Hue*Random.FRandRange(.38f,1.43f);
            if(K==2)C0=Hue*.90;
            for(const V& G:{V1,V2,V3,V4}){P.Add(G);N.Add(Up);Ink.Add(Skyline::Paint(C0));}
            Edges.Append({Q,Q+2,Q+1,Q,Q+3,Q+2});
        }
    }
    void Build(int K){
        FRandomStream Random(7461+K*991);
        const auto C=DzHabitat::Centre(K);
        const int CX=FMath::RoundToInt(C.x/400.)*400,CY=FMath::RoundToInt(C.y/400.)*400;
        constexpr int Side=241;
        Sample Last[Side]{};
        for(int I=0;I<Side;++I){
            Sample Diag{},Prev{};
            for(int J=0;J<Side;++J){
                const auto Q=At(K,CX+50*(I-120),CY+50*(J-120));
                if(I && J){
                    Triangle(Diag,Last[J],Q);
                    Triangle(Diag,Q,Prev);
                    Litter(K,Diag,Last[J],Q,Random);
                }
                Diag=Last[J];Last[J]=Q;Prev=Q;
            }
        }
    }
};
static void Floor(ASurvivalSceneryActor& Owner,UMaterialInterface* Material){
    for(int K=0;K<DzHabitat::Count;++K){
        Skin S;S.Build(K);
        if(!S.P.Num())continue;
        auto* M=NewObject<UProceduralMeshComponent>(&Owner);
        M->SetupAttachment(Owner.GetRootComponent());
        M->SetCanEverAffectNavigation(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCastShadow(false);M->RegisterComponent();M->SetWorldLocation(Owner.ValleyOrigin);
        M->CreateMeshSection(0,S.P,S.Edges,S.N,TArray<FVector2D>(),S.Ink,TArray<FProcMeshTangent>(),false);
        M->SetMaterial(0,Material);M->SetCullDistance(23500.f);
    }
}
}

void DZBuildVista(ASurvivalSceneryActor& Owner){
    UWorld* W=Owner.GetWorld();
    if(!W)return;
    if(auto* Mat=SurvivalArt::Find(TEXT("AvatarV1"))){
        DzRidges::Floor(Owner,Mat);
        DzRidges::Skyline Ridge;
        for(int I=0;I<3;++I)Ridge.Range(I);
        auto* M=NewObject<UProceduralMeshComponent>(&Owner,TEXT("DZVistaRidges"));
        M->SetupAttachment(Owner.GetRootComponent());
        M->SetCanEverAffectNavigation(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCastShadow(false);M->RegisterComponent();M->SetWorldLocation(Owner.ValleyOrigin);
        M->CreateMeshSection(0,Ridge.P,Ridge.Edges,Ridge.N,TArray<FVector2D>(),Ridge.Ink,TArray<FProcMeshTangent>(),false);
        M->SetMaterial(0,Mat);
    }
    AExponentialHeightFog* FogActor=nullptr;
    for(TActorIterator<AExponentialHeightFog> It(W);It;++It){FogActor=*It;break;}
    if(!FogActor)FogActor=W->SpawnActor<AExponentialHeightFog>(Owner.ValleyOrigin,FRotator::ZeroRotator);
    if(FogActor){
        auto* H=FogActor->GetComponent();
        H->SetMobility(EComponentMobility::Movable);
        H->SetWorldLocation(Owner.ValleyOrigin);
        H->SetVolumetricFog(false);
        H->SetStartDistance(1600.f);
        H->SetFogMaxOpacity(.82f);
        H->SetFogDensity(.018f);
        H->SetFogHeightFalloff(.073f);
        H->SetFogInscatteringColor(FLinearColor(.35f,.48f,.64f));
        H->SetDirectionalInscatteringColor(FLinearColor(.64f,.47f,.29f));
        H->SetDirectionalInscatteringStartDistance(3200.f);
        H->SetDirectionalInscatteringExponent(5.f);
    }
    int Lights=0;
    for(TActorIterator<ADirectionalLight> It(W);It;++It){
        if(auto* Sun=It->FindComponentByClass<UDirectionalLightComponent>()){
            if(Sun->Mobility!=EComponentMobility::Movable)Sun->SetMobility(EComponentMobility::Movable);
            Sun->SetDynamicShadowDistanceMovableLight(3400.f);
            Sun->SetDynamicShadowCascades(2);
            Sun->SetCascadeDistributionExponent(2.4f);
            Sun->SetShadowDistanceFadeoutFraction(.28f);
            Sun->SetLightColor(FLinearColor(1.f,.877f,.727f));
            ++Lights;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("DZVista ridges=3 fog=%d sun=%d"),int(FogActor!=nullptr),Lights);
}
