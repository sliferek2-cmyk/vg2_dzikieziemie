#include "SurvivalCharacter.h"
#include "SurvivalAvatarView.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalLegIK.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

namespace DzHero {
    /** Smooth influence over a band in bind space. */
    static double Fade(double A,double B,double X){
        double T=FMath::Clamp((X-A)/(B-A),0.,1.);
        return T*T*(3.-2.*T);
    }

    /** Solve both knees from the actual step and stirrup positions. */
    struct Frame {
        double H,Hip;
        bool Mounted;
        FVector Pelvis,Ankle[2],Knee[2],Swing[2];
        FTransform ArmTop[2],ArmBottom[2],ThighPose[2],ShinPose[2];
        /** Rotate a bind segment into its solved pose without collapsing its cross section. */
        static FTransform Segment(FVector A,FVector B,FVector C,FVector D){
            const auto Q=FQuat::FindBetweenNormals((B-A).GetSafeNormal(),(D-C).GetSafeNormal());
            return FTransform(Q,C-Q.RotateVector(A));
        }
        Frame(double Cm,double Phase,double Rate,bool Riding,bool Crouch,FVector Seat)
            : H(Cm),Hip(H*.51),Mounted(Riding)
        {
            const double Bob=FMath::Sin(4.*UE_PI*Phase)*Rate;
            Pelvis=Mounted?Seat:FVector(Crouch?-8:0,0,Hip+Bob*1.6-(Crouch?H*.155:0.));
            for(int I=0;I<2;++I){
                const double Side=I?1.:-1.;
                const auto Step=SurvivalLegIK::Sample(Phase,I!=0,26.,16.);
                Ankle[I]=Mounted?Seat+FVector(10,Side*44.,-61.):FVector(Step.Offset*Rate,Side*H*.068,H*.045+Step.Lift*Rate);
                const FVector Start=Pelvis+FVector(0,Side*H*.065,0);
                const FVector D=Ankle[I]-Start;
                const auto S=SurvivalLegIK::Solve(.235*H,.235*H,D.Size());
                const auto Axis=D.GetSafeNormal();
                const auto Pole=FVector(1.,Mounted?Side*.35:0.,0.);
                Knee[I]=Start+Axis*S.Along+(Pole-Axis*FVector::DotProduct(Axis,Pole)).GetSafeNormal()*S.Bend;
                Swing[I]=FVector(-Step.Offset*Rate*.80,0,FMath::Abs(Step.Offset*Rate)*.15);
                if(Mounted){
                    const FVector Root(0,Side*.066*H,Hip),Joint(2,Side*.090*H,.265*H),Boot(1,Side*.134*H,.045*H);
                    ThighPose[I]=Segment(Root,Joint,Start,Knee[I]);
                    ShinPose[I]=Segment(Boot,Joint,Ankle[I],Knee[I]);
                    const FVector Shoulder(0,Side*.132*H,H*.785),Elbow(-.018*H,Side*.18*H,H*.62),Palm(H*.05,Side*.19*H,H*.465);
                    const auto Upper=Pelvis+Shoulder-FVector(0,0,Hip);
                    const auto Grip=Seat+FVector(53,Side*15.,33);
                    const auto ToGrip=Grip-Upper;
                    const auto Line=ToGrip.GetSafeNormal();
                    const auto JointFit=SurvivalLegIK::Solve((Elbow-Shoulder).Size(),(Palm-Elbow).Size(),ToGrip.Size());
                    const FVector Outward(0,Side*.65,-1.);
                    const auto Bent=Upper+Line*JointFit.Along+
                        (Outward-Line*FVector::DotProduct(Line,Outward)).GetSafeNormal()*JointFit.Bend;
                    ArmTop[I]=Segment(Shoulder,Elbow,Upper,Bent);
                    ArmBottom[I]=Segment(Palm,Elbow,Grip,Bent);
                }
            }
        }
        /** Warp the dressed bind pose, keeping head, hair and torso together. */
        FVector Skin(FVector P,double Arm) const {
            const double Z=P.Z/H,Side=P.Y<0?-1.:1.;
            const int I=Side>0?1:0;
            const auto Upper=P+Pelvis-FVector(0,0,Hip);
            FVector Out=Upper;
            if(Z<.535){
                const double LegY=FMath::Abs(P.Y);
                if(Mounted){
                    const auto Boot=Ankle[I]+P-FVector(1,Side*.134*H,H*.045);
                    auto Bent=FMath::Lerp(Boot,ShinPose[I].TransformPosition(P),Fade(.055,.15,Z));
                    Bent=FMath::Lerp(Bent,ThighPose[I].TransformPosition(P),Fade(.22,.31,Z));
                    Out=FMath::Lerp(Upper,Bent,(1.-Fade(.41,.535,Z))*Fade(.004,.069,LegY/H));
                }else{
                    const double Shin=Fade(.07,.265,Z),Thigh=Fade(.265,.535,Z);
                    const auto LowerMove=Ankle[I]-FVector(0,Side*H*.068,H*.045);
                    const auto MidMove=Knee[I]-FVector(2,Side*H*.066,H*.265);
                    FVector Shift=FMath::Lerp(FMath::Lerp(LowerMove,MidMove,Shin),Pelvis-FVector(0,0,Hip),Thigh);

                    Out=FMath::Lerp(Upper,P+Shift,1.-Fade(.46,.535,Z));
                }
            }
            if(Arm>0.){
                const double Bend=1.-Fade(.47,.80,Z);
                const auto ArmPose=Mounted?FMath::Lerp(ArmBottom[I].TransformPosition(P),ArmTop[I].TransformPosition(P),
                    Fade(.57,.665,Z)):Upper+Swing[I]*Bend;
                Out=FMath::Lerp(Out,ArmPose,Arm*(1.-Fade(.75,.82,Z)));
            }
            return Out;
        }
    };
}

/** Cache the actual creator mesh until an appearance field or worn slot changes. */
void ASurvivalCharacter::ShowHero(bool Mounted,FVector Seat)
{
    auto Style=Appearance;
    for(int I=0;I<6;++I) Style.Worn[I]=Inventory->GetWorn(I)!=ESurvivalItem::None;
    if(!HeroMesh){
        HeroMesh=NewObject<UProceduralMeshComponent>(this);
        HeroMesh->SetupAttachment(GetRootComponent());
        HeroMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        HeroMesh->SetCanEverAffectNavigation(false);
        HeroMesh->RegisterComponent();
    }
    if(!HeroBind.Num() || FMemory::Memcmp(Style.Value,HeroStyle.Value,sizeof(Style.Value)) ||
       FMemory::Memcmp(Style.Worn,HeroStyle.Worn,sizeof(Style.Worn))){
        HeroBind.Reset();
        HeroArm.Reset();
        HeroMesh->ClearAllMeshSections();
        if(!SurvivalAvatar::Rebuild(*HeroMesh,Style)) return;
        HeroStyle=Style;
        HeroBind.SetNum(HeroMesh->GetNumSections());
        for(int I=0;I<HeroBind.Num();++I){
            auto* Section=HeroMesh->GetProcMeshSection(I);
            if(!Section) continue;
            for(const auto& V:Section->ProcVertexBuffer) HeroBind[I].Add(V.Position);
        }
    }
    HeroMesh->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
    HeroMesh->SetVisibility(true);
    DzHero::Frame Motion(Style.Cm(),DemoPhase,FMath::Min(1.,GetVelocity().Size2D()/140.),Mounted,bIsCrouched,Seat);
    for(int I=0;I<HeroBind.Num();++I){
        const auto& Rest=HeroBind[I];
        if(!Rest.Num()) continue;
        TArray<FVector> P,N;
        P.Reserve(Rest.Num());
        for(int K=0;K<Rest.Num();++K){
            const auto B=Rest[K];
            const double Arm=I?0.:HeroArm.IsValidIndex(K)?HeroArm[K]:
                DzHero::Fade(.082,.127,FMath::Abs(B.Y)/Style.Cm())*DzHero::Fade(.30,.39,B.Z/Style.Cm());
            P.Add(Motion.Skin(B,Arm));
        }
        const auto& Faces=HeroMesh->GetProcMeshSection(I)->ProcIndexBuffer;
        N.Init(FVector::ZeroVector,P.Num());
        for(int K=0;K+2<Faces.Num();K+=3){
            const auto A=Faces[K],B=Faces[K+1],C=Faces[K+2];
            const FVector Normal=FVector::CrossProduct(P[C]-P[A],P[B]-P[A]);
            N[A]+=Normal;N[B]+=Normal;N[C]+=Normal;
        }
        for(auto& Dir:N) Dir.Normalize();
        HeroMesh->UpdateMeshSection(I,P,N,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
    }
}

/** Exercise the real sandbox, camera and mount bindings, including dismount. */
void ASurvivalCharacter::HeroCheck(){
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted) return;
    const int T=++RideTestFrame;
    const auto Press=[&](FKey Key){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    };
    if(T==3){
        using namespace SurvivalAvatar;
        Appearance.Set(Body,1);
        Appearance.Set(Hair,2);
        RefreshPreview();
    }
    if(T==36) Press(EKeys::Enter);
    if(T==44 || T==230) Press(EKeys::F10);
    if(T==76) Press(EKeys::F9);
    if(T==108 || T==112 || T==144) Press(EKeys::F8);
    if(T==130 || T==196) Press(EKeys::E);
    if(T>40) PC->SetControlRotation(FRotator(-12,T>145 && T<195?72.:0.,0));
    if((T>78 && T<105) || (T>150 && T<185)) AddMovementInput(FVector::ForwardVector,1.f);
    // Only the QA probe changes position. E must refuse the distant animal, then allow return.
    if(T==235 || T==249) SetActorLocation(GetActorLocation()+FVector(T==235?-500.:500.,0,0),false,nullptr,ETeleportType::TeleportPhysics);
    if(T==240 || T==260 || T==275) Press(EKeys::E);

    if(T==110 || T==124 || T==141 || T==172 || T==222 || T==246 || T==267 || T==295){
        UE_LOG(LogTemp,Display,TEXT("CallQA t=%d waiting=%d mounted=%d wolf=%d mesh=%u"),
            T,WaitingMount,RidingDemo,WolfActive,RiderMesh?RiderMesh->GetUniqueID():0u);
        if(T==124) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("call.png"),false,false);
    }
    if(T==29 || T==70 || T==98 || T==141 || T==172 || T==222 || T==253){
        const bool Show=HeroMesh && HeroMesh->IsVisible();
        const int V=Show && HeroBind.Num()?HeroBind[0].Num():0;
        UE_LOG(LogTemp,Display,TEXT("HeroQA t=%d profile=%d body=%d cm=%d visible=%d vertices=%d horse=%d match=%d"),
            T,Appearance.Value[SurvivalAvatar::Count-1],Appearance.Value[SurvivalAvatar::Body],Appearance.Cm(),Show,V,
            int(RidingDemo && RiderMesh && RiderMesh->IsVisible()),!FMemory::Memcmp(HeroStyle.Value,Appearance.Value,sizeof(Appearance.Value)));
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("hero%d.png"),T),false,false);
    }
}
