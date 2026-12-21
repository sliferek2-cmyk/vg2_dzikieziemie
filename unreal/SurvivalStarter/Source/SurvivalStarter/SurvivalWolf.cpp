#include "SurvivalCharacter.h"
#include "SurvivalArt.h"
#include "SurvivalLegIK.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "SurvivalInventoryComponent.h"
#include "Engine/World.h"

namespace DzWolf {
    struct Ring {FVector P; double Width,Depth; uint32 Dye;};
    struct Coat {
        TArray<FVector> P,N;
        TArray<int32> F;
        TArray<FColor> C;
        /** Sweep tapered sections along a bone or the spine, preserving a fixed vertex layout. */
        void Sweep(std::initializer_list<Ring> Rows,int S=10,bool Fur=false){
            int J=0;
            const auto Axis=(Rows.end()[-1].P-Rows.begin()->P).GetSafeNormal();
            const auto V=FVector::CrossProduct(Axis,FMath::Abs(Axis.Y)>.95?FVector::UpVector:FVector::RightVector).GetSafeNormal();
            const auto U=FVector::CrossProduct(V,Axis);
            for(const auto& R:Rows){
                const int Base=P.Num();
                const auto Tint=FLinearColor::FromSRGBColor(FColor(R.Dye>>16,(R.Dye>>8)&255,R.Dye&255));
                for(int I=0;I<S;++I){
                    const double A=2.*UE_PI*I/S;
                    const double H=FMath::Sin(A);
                    P.Add(R.P+U*(R.Width*FMath::Cos(A))+V*(R.Depth*H));
                    const float Shade=Fur?FMath::Clamp(float(.91-.54*H+.075*FMath::Sin(4.7*I+J)),.32f,1.58f):1.f;
                    auto Color=(Tint*Shade).ToFColor(false);Color.A=255;C.Add(Color);
                    if(J){
                        const int L=Base+I,Rt=Base+(I+1)%S;
                        F.Append({L-S,L,Rt-S,Rt-S,L,Rt});
                    }
                }
                ++J;
            }
        }
        /** Closed tapered strand with a full proximal section. */
        void Tuft(FVector A,FVector B,double Radius,uint32 Dye){
            Sweep({{A,.01,.01,Dye},{FMath::Lerp(A,B,.25),Radius,Radius*.82,Dye},{B,.02,.02,Dye}},7);
        }
        /** Smooth within each independent fur patch, eye, paw and strap. */
        void Finish(){
            N.Init(FVector::ZeroVector,P.Num());
            for(int I=0;I<F.Num();I+=3){
                int A=F[I],B=F[I+1],D=F[I+2];
                const auto Normal=FVector::CrossProduct(P[D]-P[A],P[B]-P[A]);
                N[A]+=Normal;N[B]+=Normal;N[D]+=Normal;
            }
            for(auto& Dir:N) Dir.Normalize();
        }
    };
}

/** A travelling wolf with independent gait, planted paws, hackles, tack and a moving saddle. */
void ASurvivalCharacter::AnimateWolf(float Dt,double Speed){
    using namespace DzWolf;
    Coat M;
    const bool Run=Speed>490;
    const double Strength=FMath::Min(1.,Speed/90.),Stride=Run?76.:46.;
    RiderCycle=FMath::Fmod(RiderCycle+Dt*(Speed>4.?Speed/(4.*Stride):.32),1.);
    const double T=2.*UE_PI*RiderCycle;
    const double Lift=Strength*(Run?7.:3.)*FMath::Sin(2.*T)+1.2*FMath::Sin(T);
    const FVector Bob(0,0,Lift),Seat=Bob+FVector(0,0,158);
    const auto Head=Bob+FVector(108,0,158+2.*FMath::Cos(T));
    constexpr uint32 Ash=0x757e87,Silver=0xa3a9aa,White=0xd6d2c3,Dark=0x303743,Coal=0x13151b,
        Mane=0x535e6c,Leather=0x49271e,Gold=0xc28b41,Red=0x852d28;
    M.Sweep({{Bob+FVector(-116,0,109),1,2,Dark},{Bob+FVector(-95,0,108),24,29,Mane},
        {Bob+FVector(-69,0,107),34,39,Ash},{Bob+FVector(-24,0,111),28,32,Ash},
        {Bob+FVector(22,0,106),34,38,Silver},{Bob+FVector(60,0,109),40,52,Silver},
        {Bob+FVector(88,0,120),27,37,White},{Bob+FVector(98,0,127),1,1,White}},16,true);
    M.Sweep({{Bob+FVector(32,0,116),27,30,Mane},{Bob+FVector(60,0,134),41,43,Ash},
        {Bob+FVector(87,0,149),36,39,Silver},{Head,26,29,White}},14,true);
    M.Sweep({{Head+FVector(-30,0,-6),12,16,Mane},{Head+FVector(-10,0,0),31,33,Ash},
        {Head+FVector(12,0,1),30,30,Silver},{Head+FVector(32,0,0),21,19,Ash},
        {Head+FVector(48,0,-4),14,11,White},{Head+FVector(62,0,-5),11,9,Silver},
        {Head+FVector(65,0,-5),10,8,Coal},{Head+FVector(68,0,-4),1,1,Coal}},14,true);
    M.Sweep({{Head+FVector(58,0,-3),9,7,Coal},{Head+FVector(64,0,-2),12,9,Coal},
        {Head+FVector(70,0,-2),9,7,Coal},{Head+FVector(72,0,-2),.1,.1,Coal}},10);
    M.Sweep({{Head+FVector(9,0,-14),17,12,White},{Head+FVector(36,0,-17),14,7,White},
        {Head+FVector(59,0,-14),9,4,Dark},{Head+FVector(61,0,-14),.1,.1,Coal}},10);
    const double Tail=13*FMath::Sin(T);
    M.Sweep({{Bob+FVector(-87,0,118),10,10,Mane},{Bob+FVector(-120,Tail*.3,106),17,18,Ash},
        {FVector(-147,Tail,77+Lift),22,24,Silver},{FVector(-170,Tail*1.35,57+Lift),18,19,Ash},
        {FVector(-192,Tail*1.7,51+Lift),12,13,Dark},{FVector(-215,Tail*2,53+Lift),.2,.2,Coal}},11,true);
    for(double Side:{-1.,1.}){
        const auto H=[&](double X,double Y,double Z){return Head+FVector(X,Y*Side,Z);};
        M.Sweep({{H(-9,17,13),17,14,Ash},{H(-9,20,29),13,10,Dark},{H(-12,25,53),.3,.3,Coal}},8);
        M.Tuft(H(2,20,24),H(-9,25,49),6,0xb18376);
        M.Tuft(H(17,24,7),H(35,17,4),5.5,Coal);
        M.Tuft(H(22,25,6),H(33,21,5),3.7,0xffb52c);
        M.Tuft(H(25,27,6),H(28,26,4),2.1,Coal);
        M.Tuft(H(18,26,10),H(37,18,6),3.3,Dark);
        M.Tuft(H(30,14,-9),H(34,14,-21),2.6,White);
        for(int I=0;I<6;++I){
            M.Tuft(H(10,21,15-I*5),H(-26-I*4,38-I,2-I*7),10,I<2?Mane:I<4?Silver:White);
            M.Tuft(Bob+FVector(70-I*4,26*Side,160-I*7),Bob+FVector(32-I*5,42*Side,154-I*9),12,I%2?Mane:Ash);
        }
        for(int Rear=0;Rear<2;++Rear){
            const double X=Rear?-75.:60.;
            const auto Step=SurvivalLegIK::Sample(RiderCycle+(Rear?(Run?.38:.5):0.),Side>0,Stride,Run?34.:22.);
            const FVector Paw(X+Strength*Step.Offset,Side*23.,8+Strength*Step.Lift);
            const FVector Joint=Bob+FVector(X,Side*23.,110);
            const auto Knee=FMath::Lerp(Joint,Paw,.47)+FVector(Rear?26:-10,0,3);
            const auto Hock=FMath::Lerp(Knee,Paw,.55)+FVector(Rear?-28:-5,0,0);
            M.Sweep({{Joint+FVector(0,0,18),7,8,Mane},{Joint,18,22,Ash},{Knee,11,14,Silver},
                {Hock,8,9,Silver},{Paw,7,8,White}},10);
            M.Sweep({{Paw+FVector(-10,0,0),.5,.5,Dark},{Paw,10,9,Silver},{Paw+FVector(12,0,-1),11,7,White},
                {Paw+FVector(19,0,-3),1,2,Dark}},8);
            for(int I=-1;I<=1;++I) M.Tuft(Paw+FVector(11,5*I,-1),Paw+FVector(22,6*I,-5),3,Coal);
        }
        const auto Strap=[&](FVector A,FVector B,double W,uint32 Color){
            M.Sweep({{A,W,W,Color},{B,W,W,Color}},7);
        };
        Strap(Seat+FVector(1,Side*25,-10),Seat+FVector(12,Side*44,-62),2.3,Leather);
        Strap(Seat+FVector(5,Side*44,-71),Seat+FVector(24,Side*44,-71),1.6,Gold);
        Strap(Seat+FVector(12,Side*44,-61),Seat+FVector(5,Side*44,-71),1.4,Gold);
        Strap(Seat+FVector(12,Side*44,-61),Seat+FVector(24,Side*44,-71),1.4,Gold);
        Strap(Seat+FVector(53,Side*15,33),H(-21,32,-10),1.35,Leather);
        Strap(H(-21,32,-10),H(20,25,-9),1.45,Leather);
    }
    for(int I=0;I<6;++I) M.Tuft(Head+FVector(-19-I*7,0,16-I*3),Head+FVector(-40-I*8,0,39-I*4),10,Dark);
    M.Sweep({{Seat+FVector(-38,0,-29),30,4,Gold},{Seat+FVector(-34,0,-29),36,21,Red},
        {Seat+FVector(29,0,-29),37,20,Red},{Seat+FVector(34,0,-29),33,5,Gold}},14);
    M.Sweep({{Seat+FVector(-31,0,-5),20,4,Gold},{Seat+FVector(-24,0,-8),31,12,Leather},
        {Seat+FVector(22,0,-11),30,10,Leather},{Seat+FVector(27,0,-9),20,4,Gold}},12);
    M.Finish();
    if(!RiderMesh->GetNumSections()){
        RiderMesh->CreateMeshSection(0,M.P,M.F,M.N,TArray<FVector2D>(),M.C,TArray<FProcMeshTangent>(),false);
        RiderMesh->SetMaterial(0,SurvivalArt::Find(TEXT("AvatarV1")));
    }else RiderMesh->UpdateMeshSection(0,M.P,M.N,TArray<FVector2D>(),M.C,TArray<FProcMeshTangent>());
    if(RidingDemo) ShowHero(true,Seat);
}

/** Park this player's only mount on a nearby walkable spot, leaving the camera and pawn in place. */
bool ASurvivalCharacter::CallMount(){
    const auto Here=GetActorLocation();
    const auto Facing=FRotator(0,GetControlRotation().Yaw,0);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MountParking),false,this);
    for(double Yaw : {0.,52.,-52.,95.,-95.,180.}){
        const auto Point=Here+FRotator(0,Facing.Yaw+Yaw,0).Vector()*235.;
        FHitResult Floor;
        if(!GetWorld()->LineTraceSingleByChannel(Floor,Point+FVector(0,0,85),Point-FVector(0,0,235),ECC_Visibility,Query)
            || Floor.ImpactNormal.Z<.87 || FMath::Abs(Floor.ImpactPoint.Z-Here.Z+GetCapsuleComponent()->GetScaledCapsuleHalfHeight())>53.) continue;
        const auto Spot=Floor.ImpactPoint+FVector(0,0,2);
        const auto Rotation=FRotator(0,Facing.Yaw+Yaw+90.,0);
        if(GetWorld()->LineTraceTestByChannel(Here,Spot+FVector(0,0,90),ECC_Visibility,Query) ||
           GetWorld()->OverlapBlockingTestByChannel(Spot+FVector(0,0,109),Rotation.Quaternion(),ECC_Pawn,
              FCollisionShape::MakeBox(FVector(146,46,87)),Query)) continue;
        MountPoint=Spot; MountYaw=Rotation.Yaw;
        WaitingMount=true;
        return true;
    }
    Inventory->SetNotice(TEXT("Brak miejsca dla wierzchowca. Wyjdź na otwartą przestrzeń."));
    return false;
}

/** Interact only within reach. Ordinary E bindings remain available away from the animal. */
bool ASurvivalCharacter::MountAction(){
    if(GetNetMode()!=NM_Standalone || bBuildMode || bClimbing || MenuVisible || bJournalOpen) return false;
    if(RidingDemo){
        if(!GetCharacterMovement()->IsMovingOnGround() || !CallMount()) return true;
        RidingDemo=false;
        TargetCameraDistance=SavedFootZoom;
        SetForestView(false);
        Inventory->SetNotice(TEXT("Zsiadłeś. E przy wierzchowcu, aby wsiąść."));
        return true;
    }
    if(!WaitingMount || bIsCrouched || !GetCharacterMovement()->IsMovingOnGround()) return false;
    const auto Delta=MountPoint-GetActorLocation();
    if(Delta.SizeSquared2D()>290.*290. || FMath::Abs(Delta.Z+GetCapsuleComponent()->GetScaledCapsuleHalfHeight())>66.) return false;
    const auto Forward=FRotator(0,GetControlRotation().Yaw,0).Vector();
    if(Delta.SizeSquared2D()>65.*65. && FVector::DotProduct(Delta.GetSafeNormal2D(),Forward)<.35) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MountReach),false,this);
    if(GetWorld()->LineTraceTestByChannel(GetActorLocation(),MountPoint+FVector(0,0,100),ECC_Visibility,Query)) return false;
    SavedFootZoom=TargetCameraDistance;
    RidingDemo=true;WaitingMount=false;TargetCameraDistance=525.f;
    Inventory->SetNotice(TEXT("E   Zsiądź     Shift   Sprint"));
    return true;
}

/** Follow the player only while ridden. A parked animal retains its world transform. */
bool ASurvivalCharacter::UpdateMount(float Dt){
    if(!RidingDemo && !WaitingMount){
        if(RiderMesh) RiderMesh->SetVisibility(false);
        return true;
    }
    const bool Wolf=(FParse::Param(FCommandLine::Get(),TEXT("DZCheck")) && FParse::Param(FCommandLine::Get(),TEXT("WolfQA")));
    if(!RiderMesh){
        RiderMesh=NewObject<UProceduralMeshComponent>(this);
        RiderMesh->SetupAttachment(GetRootComponent());
        RiderMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        RiderMesh->SetCanEverAffectNavigation(false);
        RiderMesh->RegisterComponent();
    }
    if(Wolf!=WolfActive){
        RiderMesh->ClearAllMeshSections();
        WolfActive=Wolf;
        RiderCycle=0;
    }
    RiderMesh->SetAbsolute(!RidingDemo,!RidingDemo,false);
    if(RidingDemo){
        RiderMesh->SetRelativeLocationAndRotation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),FRotator::ZeroRotator);
    }else{
        RiderMesh->SetWorldLocationAndRotation(MountPoint,FRotator(0,MountYaw,0));
    }
    RiderMesh->SetVisibility(true);
    const double Speed=RidingDemo?GetVelocity().Size2D():0.;
    if(Wolf){AnimateWolf(Dt,Speed);return true;}
    return AnimateRider(Dt,Speed);
}
