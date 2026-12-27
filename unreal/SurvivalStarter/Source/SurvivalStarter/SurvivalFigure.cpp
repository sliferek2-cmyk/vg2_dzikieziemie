#include "SurvivalCharacter.h"
#include "SurvivalNocking.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalAvatarView.h"
#include "SurvivalForgeView.h"
#include "SurvivalArt.h"
#include "SurvivalHands.h"
#include "SurvivalScabbard.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Materials/MaterialInterface.h"
#include "SurvivalLegIK.h"
#include "SurvivalMelee.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace DzFigure {
using V=FVector;
using Item=SurvivalInventory::Item;
// Rest and posed joints share the creator's 175 cm reference space.
struct Limb {
    V a,b,c,start,joint,end;
    bool platedBoot=false;
    FQuat upper,lower,sole=FQuat::Identity;
    void solve(V A,V B,V C,V Root,V Goal,V Pole){
        a=A;b=B;c=C;start=Root;
        const V axis=(Goal-Root).GetSafeNormal();
        const auto bend=SurvivalLegIK::Solve((B-A).Size(),(C-B).Size(),(Goal-Root).Size());
        const V normal=(Pole-axis*V::DotProduct(Pole,axis)).GetSafeNormal();
        joint=Root+axis*bend.Along+normal*bend.Bend;
        end=Root+axis*bend.Reach;
        upper=FQuat::FindBetweenNormals((B-A).GetSafeNormal(),(joint-Root).GetSafeNormal());
        lower=FQuat::FindBetweenNormals((C-B).GetSafeNormal(),(end-joint).GetSafeNormal());
    }
    void skin(V p,V n,double amount,V& point,V& normal,bool leg)const{
        const double t=DzMelee::smooth(.5+V::DotProduct(p-b,(c-a).GetSafeNormal())/14.);
        V moved=FMath::Lerp(start+upper.RotateVector(p-a),joint+lower.RotateVector(p-b),t);
        V rotated=FMath::Lerp(upper.RotateVector(n),lower.RotateVector(n),t);
        if(leg){
            // The entire toe box follows the sole, with flex confined to the ankle.
            const double boot=platedBoot?DzMelee::smooth((16.+9.*DzMelee::smooth((p.X-7.)/8.)-p.Z)/7.):DzMelee::smooth((14.-p.Z)/9.);
            moved=FMath::Lerp(moved,end+sole.RotateVector(p-c),boot);
            rotated=FMath::Lerp(rotated,sole.RotateVector(n),boot);
        }
        point=FMath::Lerp(point,moved,amount);
        normal=FMath::Lerp(normal,rotated,amount).GetSafeNormal();
    }
};

template<class T> T* part(ASurvivalCharacter* Owner,USceneComponent* Parent){
    auto* Mesh=NewObject<T>(Owner);
    Mesh->SetupAttachment(Parent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->RegisterComponent();
    return Mesh;
}
}

bool ASurvivalCharacter::OutsideView()const{
    auto* PC=Cast<APlayerController>(Controller);
    return WalkDemo || (PC && PC->GetViewTarget() && PC->GetViewTarget()!=this);
}

void ASurvivalCharacter::HideFigure(){
    if(Figure)Figure->SetVisibility(false,true);
    BowCase->SetVisibility(false);
    BackQuiver->SetVisibility(false);
}

bool ASurvivalCharacter::PoseFigure(float Dt){
    using V=FVector;
    using Item=SurvivalInventory::Item;
    using Style=DzMelee::Style;
    if(!Figure){
        Figure=DzFigure::part<UProceduralMeshComponent>(this,GetRootComponent());
        FigureArmour=DzFigure::part<UProceduralMeshComponent>(this,Figure);
        FigureWeapon=DzFigure::part<UProceduralMeshComponent>(this,Figure);
        FigureArrow=DzFigure::part<UProceduralMeshComponent>(this,Figure);
        FigureTool=DzFigure::part<UStaticMeshComponent>(this,Figure);
        FigureBuckler=DzFigure::part<UProceduralMeshComponent>(this,Figure);
        FigureShield=DzFigure::part<UStaticMeshComponent>(this,Figure);
        FigureShaft=DzFigure::part<UStaticMeshComponent>(this,Figure);
        FigureUpper=DzFigure::part<UStaticMeshComponent>(this,Figure);
        FigureLower=DzFigure::part<UStaticMeshComponent>(this,Figure);
        for(auto* String:{FigureUpper.Get(),FigureLower.Get()}){
            String->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
            SurvivalArt::Apply(*String,TEXT("Cord"));
        }
        SurvivalArt::ApplyEquipment(*FigureShield,Item::WoodenShield,V::ZeroVector,FRotator::ZeroRotator);
        ShieldAlignment=FigureShield->GetRelativeRotation().Quaternion();
    }
    auto Look=Appearance;
    for(int I=0;I<6;++I)Look.Worn[I]=Inventory->GetWorn(I)!=ESurvivalItem::None;
    if(SurvivalInventory::Harness(Item(Inventory->GetWorn(0))))Look.Set(SurvivalAvatar::Hair,0);
    const auto Plate=static_cast<Item>(Inventory->GetWorn(int32(SurvivalEquipment::Slot::Chest)));
    const double Unit=Look.Cm()/175.;
    bool Changed=FigureRest.IsEmpty() || FigurePlate!=int(Plate);
    for(int I=0;I<6;++I)Changed|=Look.Worn[I]!=FigureStyle.Worn[I];
    for(int I=0;I<SurvivalAvatar::Count;++I)Changed|=Look.Value[I]!=FigureStyle.Value[I];
    if(Changed){
        if(!SurvivalAvatar::Rebuild(*Figure,Look)){HideFigure();return false;}
        FigureRest.Reset();FigureNormals.Reset();FigureColors.Reset();
        for(const auto& Vertex:Figure->GetProcMeshSection(0)->ProcVertexBuffer){
            FigureRest.Add(Vertex.Position/Unit);FigureNormals.Add(Vertex.Normal);FigureColors.Add(Vertex.Color);
        }
        FigurePos.SetNumUninitialized(FigureRest.Num());
        FigureN.SetNumUninitialized(FigureRest.Num());
        DzForge::Armour(*FigureArmour,0,Plate,Look);
        FigureStyle=Look;FigurePlate=int(Plate);
    }
    Figure->SetVisibility(true);
    auto W=CombatWeapon();
    if(W==Item::None)W=static_cast<Item>(Inventory->GetActiveVisualItem(ActiveWeaponSlot,EquippedTool));
    const bool Bow=SurvivalInventory::IsBow(W);
    const bool Local=SurvivalInventory::LocalBow(W);
    const bool Forged=SurvivalInventory::LocalWeapon(W);
    const bool Flail=W==Item::WarChain;
    const bool Empty=W==Item::None || W==Item::Fists;
    const bool Draw=Bow && Attack.Equipped==W && Attack.Mode==DzCombat::Phase::Draw;
    const bool Active=Attack.Equipped==W && Attack.Mode!=DzCombat::Phase::Idle;
    const auto Kind=DzMelee::style(W);
    const double Travel=GetCharacterMovement()->IsMovingOnGround()?GetVelocity().Size2D():0.;
    const auto Facing=FRotator(0,GetControlRotation().Yaw,0);
    const auto Direction=Facing.UnrotateVector(GetVelocity()).GetSafeNormal2D();
    auto& Gait=FigureMotion;
    const auto Grams=[&](int32 SlotId){return SurvivalInventory::UnitGrams(Inventory->WornId(SlotId));};
    Gait.armour(Dt,Inventory->ArmourGrams(),Grams(2)+Grams(3),Grams(4));
    const double Burden=Gait.burden;
    Gait.flight(Dt,GetCharacterMovement()->IsFalling(),GetVelocity().Z);
    const double Air=Gait.air,Tuck=Gait.tuck*Air*(1.-.23*Gait.legLoad),Land=Gait.compression();
    Gait.advance(Dt,Travel,Unit,Direction.X,Direction.Y,bIsCrouched,DuelTarget.IsValid(),
        bShieldShown?ShieldLift:0.,ShieldGuard.recoil/.18,GetCharacterMovement()->IsMovingOnGround());
    const double Low=Gait.crouch;
    const double Rate=Gait.weight;
    const V Vel(Gait.forward,Gait.side,0);
    const double Counter=Gait.foot(false).arm*Vel.X;
    const double Sway=Gait.sway();
    const auto Yaw=Facing.Quaternion();
    const double GroundZ=GetActorLocation().Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const auto Feet=V(GetActorLocation().X,GetActorLocation().Y,GroundZ);
    const double Dodge=Evasion.remaining>0?FMath::Sin(PI*Evasion.phase()):0.;
    const double Tilt=Evasion.roll && Dodge>0?2.*PI*FMath::Clamp((Evasion.phase()-.12)/.76,0.,1.):.21*Dodge;
    const auto RollAxis=V::CrossProduct(V::UpVector,EvadeDirection).GetSafeNormal();
    const auto Tumble=RollAxis.IsNearlyZero()?FQuat::Identity:FQuat(RollAxis,Tilt);
    const V Pivot(0,0,85.*Unit);
    Figure->SetWorldTransform(FTransform(Tumble*Yaw,Feet+Pivot-Tumble.RotateVector(Pivot),V(Unit)));
    const double Sign=W==Item::Fists?PunchSide:W==Item::WoodenSword?DzFinish::direction(SwordCut,SwordChain):1.;
    auto Swing=DzFoot::pose(W,Active?Attack.Mode:DzCombat::Phase::Idle,Attack.Time,Sign,StrikeAim);
    if(W==Item::WoodenSword && DzFinish::vertical(SwordCut)){
        Swing=DzMelee::motion(Item::BattleAxe,Active?Attack.Mode:DzCombat::Phase::Idle,
            Attack.Time*(Attack.Mode==DzCombat::Phase::Windup?.42/.2:.66/.37));
        if(SwordCut==DzFinish::Cut::Up){Swing.z=-Swing.z;Swing.pitch=-Swing.pitch;}
    }
    const double Hit=Swing.hit;
    const auto Stride=Facing.UnrotateVector(StepAxis)*(AttackStep.active && Active?Swing.load*15.:0.);
    const double TurnSide=Active && StrikeAim.side?-StrikeAim.side:Sign;
    const double Load=Swing.load,Follow=Swing.follow;
    const double Reach=Hit+.34*Follow;
    const double Brace=Gait.guard,Recoil=Gait.impact*(1.-.25*Burden);
    const double Ready=Gait.ready();
    const double Absorb=Gait.settle;
    const double Push=Bow?0.:Gait.pivot(Hit,Follow)*(1.-Dodge);
    const double Bob=Gait.bounce()-Gait.landingDepth()-Gait.braceDepth()-Burden*(2.5*Load+1.8*Follow+1.5*Air)-3.*Tuck-5.*Gait.braking()*(1.-Rate)-2.5*Push-2.5*FMath::Abs(Gait.drive)-2.*Absorb-.75*Ready*Ready-37.*Low-18.*Dodge-2.*Gait.battle
        -3.*Load-2.6*Hit-2.*Brace-3.1*Recoil;
    const double Freedom=(1.-.75*Brace)*(1.-.8*FMath::Min(1.,Hit+Load+Follow));
    const double StrikeTurn=TurnSide*(Load*29.-Hit*17.-Follow*27.);
    Gait.turn(Dt,Bow?0.:StrikeTurn);
    const double Twist=Bow?37.:-8.*Gait.lead*Tuck+(.68-.22*Burden)*StrikeTurn+(.32+.22*Burden)*Gait.shoulder+
        Counter*Freedom*(6.+5.*Gait.run)*(1.-.36*Burden)-9.*Brace+7.*Recoil;
    const double Lean=-Burden*(1.5+Rate*Vel.X*(3.+1.8*Gait.run)+3.*Land+2.*Brace+2.*Load)-21.*Low-11.*Land-9.*Tuck-5.5*Gait.drive*(1.-Air)-2.5*Absorb-2.*Follow-6.*Hit-10.*Dodge-Rate*Vel.X*(4.+9.*Gait.run)-3.*Brace+6.*Recoil;
    const double Bank=-3.*Recoil+2.*Absorb+Rate*Vel.Y*8.+(Active?StrikeAim.side*Hit*6.:0.)-.68*Sway;
    const FQuat Torso=FRotator(Lean,Twist,Bank).Quaternion();
    const FQuat Pelvis=FRotator(0,-5.*Counter+TurnSide*(12.*Load-8.*Reach-7.*Push),.86*Sway).Quaternion();
    const V Hip(1,0,89);
    const V Shift(-Burden*(2.*Load+2.3*Land+1.7*Brace)-11.*Low-5.*Land+4.*Push+7.*Reach-4.*Load-4.*Recoil-2.*Absorb+1.6*Ready+3.*ShieldBash.lift(),
        Sway+1.6*Ready+TurnSide*(3.8*Load-3.4*Reach)-2.5*Brace+2.*Absorb,Bob);
    const auto BasePose=[&](V P){return Hip+Shift+Pelvis.RotateVector(P-Hip);};
    const auto Spine=[&](V P){return Hip+Shift+Torso.RotateVector(P-Hip)+V(0,0,Gait.breath());};
    const V Neck(3,0,148);
    const FQuat Gaze=FRotator(Lean*.42,Twist*.21,Bank*.22).Quaternion();
    // Let the neck absorb part of the vertical stride oscillation.
    const V NeckAt=Spine(Neck)-V(0,0,.32*(Gait.bounce()+Rate*(5.5+2.8*Gait.run)));
    V R(32,23,111),L(19,-28,111);
    double Elev=65.,Bearing=-8.;
    const auto Aim=FRotator(FMath::Clamp(FRotator::NormalizeAxis(GetControlRotation().Pitch),-62.,62.),0,0).Quaternion();
    const V Shoulder(13,0,148);
    const int Rank=SurvivalInventory::BowRank(W);
    const double DrawDepth=Local?-DzForge::BowTip(Rank,true).X:18.;
    const auto BowPhase=Bow && Active?Attack.Mode:DzCombat::Phase::Idle;
    const auto Feed=DzNock::sample(BowPhase,Attack.Time,Attack.Power,DzCombat::Stats(W).Recovery);
    const V CaseBase=Spine(V(-22,8,115));
    const FQuat CaseFrame=Torso*FRotator(0,-37.,39.).Quaternion();
    const V CaseUp=CaseFrame.RotateVector(V::UpVector);
    const V Pickup=CaseBase+CaseUp*(Local?33.:36.);
    const V HandRest=Spine(V(29,30,110));
    const bool Feeding=Draw && Attack.Time<DzNock::Seat;
    const V ArrowForward=Aim.RotateVector(V::ForwardVector);
    const V TravelAxis=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(-CaseUp,ArrowForward),Feed.turn).RotateVector(-CaseUp);
    const auto ArchPose=DzWrist::bow(BowPhase,Attack.Time,Feed.pull,
        FMath::Max(.01f,DzCombat::Stats(W).Recovery));
    const bool LooseString=Bow && ArchPose.returning>0.;
    if(Bow){
        L=Shoulder+Aim.RotateVector(V(58,11,2));
        R=L+Aim.RotateVector(V(-DrawDepth-ArchPose.pull-ArchPose.back,3.*ArchPose.fingers.open,-1.6*ArchPose.fingers.open));
    }else if(Empty){
        if(DuelTarget.IsValid() || Gait.battle>.005){
            L=FMath::Lerp(V(4,-33,81),V(32,-15,137),Gait.battle);
            R=FMath::Lerp(V(4,33,81),V(32,15,137),Gait.battle);
            (PunchSide>0?R:L)+=V(Swing.x,Swing.y,Swing.z);
        }else{
            R=V(4,33,81);L=V(4,-33,81);
        }
    }else{
        if(Kind==Style::Thrust || Kind==Style::Staff){
            R=V(13,17,110);
            Elev=Kind==Style::Thrust?14.:21.;
            Bearing=-20.;
        }
        if(Flail)Elev=59.;
        R+=V(Swing.x,Swing.y,Swing.z);
        Elev+=Swing.pitch;Bearing+=Swing.yaw;
        if(BladeGuard.held){R=V(36,1,124);Elev=56.;Bearing=-68.;}
        if(!bShieldShown && (Kind==Style::Staff || W==Item::StoneSpear || W==Item::SunLance || W==Item::AzureFork))
            L=R+FRotator(Elev,Bearing,0).Vector()*(31.-15.*Hit);
        else if(bShieldShown){
            const double Carry=.65*Brace+.35*Gait.shield;
            L=V(25+19*Carry+15*ShieldBash.lift()-8*Recoil,-28+23*Carry-6.*Hit,
                96+31*Carry-4*Recoil+5.*Load);
            R.Y+=10.*Brace;
        }
    }
    const int ScabbardId=DzCarry::blade(W);
    const bool HasBlade=ScabbardId>=0;
    const auto& Sequence=CarryMotion;
    const auto BladeSize=DzCarry::sizing[HasBlade?ScabbardId:0];
    const double PullLength=BladeSize.tip-BladeSize.throat+3.;
    const V SheathAxis=Pelvis.RotateVector(V(-.47,-.37,-.80+Low*.36).GetSafeNormal());
    const FQuat SheathFrame=FRotationMatrix::MakeFromZY(SheathAxis,Pelvis.RotateVector(V::RightVector)).ToQuat();
    const V BeltGrip=BasePose(V(24,-23,108));
    const double Clearance=FMath::Min(54.,PullLength);
    const V CaseOrigin=BeltGrip+SheathAxis*((PullLength-Clearance)*Sequence.slide()*(1.-Sequence.turn()));
    const V DrawGrip=BeltGrip-SheathAxis*(Clearance*Sequence.slide());
    const V RearGrip=Spine(V(-25,-8,122));
    const auto CombatShield=FRotator(-8.*Brace+9.*Recoil-4.*Absorb,-46.*(1.-Brace)+12.*(Brace-Gait.shield),-5.*Recoil).Quaternion();
    const double LiftShield=Sequence.shieldLift();
    const auto BackFrame=Torso*FRotator(0,-180.,0).Quaternion();
    const auto TiltShield=FQuat::Slerp(BackFrame,CombatShield,LiftShield);
    const auto CombatBlade=FRotator(Elev,Bearing,0).Quaternion()*FRotator(-90.,0,0).Quaternion();
    // Swing clear of the hip before turning the point toward the opponent.
    const FQuat AcrossFrame=FRotationMatrix::MakeFromZY(V(.79,-.56,-.25),V::RightVector).ToQuat();
    const FQuat SweepFrame=FQuat::Slerp(SheathFrame,AcrossFrame,Sequence.at(.71,.91));
    const FQuat WeaponRot=HasBlade?FQuat::Slerp(SweepFrame,CombatBlade,Sequence.at(.91,1.10)):CombatBlade;
    DzFigure::Limb Arms[2],Legs[2];
    const bool Male=Look.Value[SurvivalAvatar::Body]!=0;
    for(int J=0;J<2;++J){
        const double S=J?1.:-1.;
        const auto Step=Gait.foot(J==1);
        const V Ankle(2,10*S,8);
        const V Joint(1,10*S,88);
        const double Front=S*Gait.lead;
        V Foot=Ankle+(Step.offset*Vel+V(0,0,Step.lift))*(1.-Air);
        Foot+=V(Front*(8.*Air+14.*Tuck)-6.*Tuck, S*(5.*Low+2.*Land+Gait.stance()),
            (19.+5.*Front)*Tuck+3.*Air);
        Foot+=V(14.*S,5.*S,0)*(1.-Rate)*Gait.battle;
        // Narrow the running track and bring each knee closer to the midline.
        Foot.Y-=S*Rate*(2.5+3.*Gait.run)*Vel.X*Vel.X;
        Foot+=Stride*(S*(Stride.Y+.5*Stride.X)>=0?1.:-.45);
        // Roll the shoe around the heel or toe instead of rotating through the floor.
        const double Rear=J?0.:Push;
        const double Pitch=Step.pitch*Vel.X*(1.-Air)-23.*Rear-(19.-12.*Front)*Tuck;
        Legs[J].sole=FRotator(Pitch,-TurnSide*17.*Rear,-Step.pitch*Vel.Y*.35).Quaternion();
        const V Fulcrum(Pitch<0?14.:-7.,0,-8.);
        Foot+=Fulcrum-Legs[J].sole.RotateVector(Fulcrum);
        Legs[J].platedBoot=SurvivalInventory::Harness(Item(Inventory->GetWorn(3)));
        Legs[J].solve(Joint,V(4,10*S,46),Ankle,BasePose(Joint),Foot,V(1,S*(.12+.32*Low-.10*Gait.run)+.21*TurnSide*Rear,0));
        V Goal=J?R:L;
        // Let the forearm trail the shoulder, especially through a reversal.
        const double ArmDrive=Gait.armFreedom()*(.42*Step.arm-.58*S*Gait.hand)*Freedom*(1.-.45*Low)*(1.-Air);
        const double CrossBody=FMath::Max(0.,ArmDrive)*Gait.run;
        if(Empty){
            const double Free=1.-Gait.battle;
            const double Pump=Rate*Gait.run*Gait.armFreedom();
            Goal+=V(25.*Low+14.*Land+15.*Air-Front*21.*Tuck,
                S*(4.*Low+13.*Air+7.*Land+Burden*(3.+3.*Land)),16.*Low+12.*Land+(23.-7.*Burden)*Air+(9.-11.*Front)*Tuck)*Free;
            Goal+=V(ArmDrive*23.+16.*Pump,
                -S*(3.*ArmDrive+4.*Pump+6.*CrossBody),Rate*3.+24.*Pump+ArmDrive*(4.+9.*Gait.run)+6.*ArmDrive*ArmDrive)*Free;
        }else if(!Bow && Kind!=Style::Staff && Kind!=Style::Thrust){
            Goal+=V(ArmDrive*(J?8.:12.),-2.*S*ArmDrive,ArmDrive*4.+Rate*Gait.run*4.);
        }
        if(!Bow && Kind!=Style::Staff && Kind!=Style::Thrust){
            if(J)Goal+=V(-3.*Brace-3.*Absorb,3.*Absorb,4.*Brace+2.*Ready+3.*Recoil);
            else if(bShieldShown)Goal+=V(-4.*Follow-5.*Hit,4.*Load-5.*Hit,-3.*Absorb+2.*Ready);
            if(!Empty)Goal+=V(8.*Low+4.*Land,S*4.*Air,5.*Air+6.*Low)*Freedom;
        }
        Goal+=V(Shift.X*.55,Shift.Y*.7,Gait.breath());
        const V Arm(2,19*S,Male?139.:137.);
        if(Bow && J){
            const V Anchor=Arms[0].end+(R-L);
            const V Lifted=Pickup+CaseUp*(Local?44.:42.)*Feed.lift;
            const V Behind=FMath::Lerp(HandRest,Lifted,Feed.reach)+V(-9,20,8)*(4.*Feed.reach*(1.-Feed.reach));
            const V InFront=FMath::Lerp(Behind,Anchor,Feed.carry)+V(6,19,12)*(4.*Feed.carry*(1.-Feed.carry));
            Goal=(Feeding?InFront:FMath::Lerp(Anchor,HandRest,Feed.rest))-V(0,0,Bob);
        }
        if(J && HasBlade){
            const double Approach=Sequence.reach(),Release=Sequence.turn();
            const V FreeHand=BasePose(V(5+11*ArmDrive,34,86+5*Rate));
            const V OnGrip=FMath::Lerp(FreeHand,DrawGrip,Approach)+V(27,0,9)*(4*Approach*(1.-Approach));
            Goal=FMath::Lerp(OnGrip-V(0,0,Bob),Goal,Release)+V(3,8,7)*(4*Release*(1.-Release));
        }
        if(!J && bShieldShown){
            const double Approach=Sequence.shieldReach();
            const V FreeHand=BasePose(V(10+10*ArmDrive,-40,85+6*Rate));
            const V OnGrip=FMath::Lerp(FreeHand,RearGrip,Approach)+V(-10,-26,10)*(4*Approach*(1.-Approach));
            Goal=FMath::Lerp(OnGrip-V(0,0,Bob),Goal,LiftShield)+V(-3,-34,14)*(4*LiftShield*(1.-LiftShield));
        }
        // Elevate the advancing shoulder and let the shield elbow yield on contact.
        const double LiftArm=FMath::Max(0.,ArmDrive)*(1.6+1.9*Gait.run);
        const double YieldArm=(!J && bShieldShown)?Recoil:0.;
        // Lift the drawing elbow into the plane of the arrow. A lateral
        // pole keeps the forearm clear of the cheek at full draw.
        const double OverShoulder=Feeding?1.-Feed.carry:Feed.rest;
        V ElbowPole=Bow && J?FMath::Lerp(Aim.RotateVector(V(-1.,1.15,.12+.17*ArchPose.pull/34.)),
            V(-.42,1.3,-.48),OverShoulder):
            V(-.5-.85*Rate*Gait.run-.4*YieldArm,S*(.76-.35*Rate*Gait.run+.3*YieldArm),-1.);
        // The sword arm crosses in front of the cuirass. Keep the elbow
        // forward until the blade clears the mouth of the scabbard.
        if(J && HasBlade)
            ElbowPole=FMath::Lerp(ElbowPole,V(1.42,.85,-.44),Sequence.at(.02,.18)*(1.-Sequence.turn()));
        if(!J && bShieldShown)
            ElbowPole=FMath::Lerp(ElbowPole,V(-.32,-1.7,-.54),Sequence.shieldReach()*(1.-LiftShield));
        Arms[J].solve(Arm,V(5,40*S,Male?116.:113.),V(Male?31.:27.,Male?53*S:50*S,Male?101.:99.),
            Spine(Arm)+V(-2.*YieldArm,0,LiftArm+2.*YieldArm),Goal+V(0,0,Bob),ElbowPole);
    }
    const V GripAxis=WeaponRot.RotateVector(V::UpVector);
    const bool BothHands=!bShieldShown && !Empty && !Bow &&
        (Kind==Style::Staff || W==Item::StoneSpear || W==Item::SunLance || W==Item::AzureFork);
    if(BothHands){
        auto& Support=Arms[0];
        Support.end=Arms[1].end+GripAxis*(31.-15.*Hit);
        Support.lower=FQuat::FindBetweenNormals((Support.c-Support.b).GetSafeNormal(),(Support.end-Support.joint).GetSafeNormal());
    }
    if(Training && DuelFrame>0 && GetNetMode()==NM_Standalone){
        const int32 FocusSide=FParse::Param(FCommandLine::Get(),TEXT("DZLeftGrip"))?0:1;
        GripShieldYaw=(Figure->GetComponentQuat()*TiltShield).Rotator().Yaw;
        GripFocus=Figure->GetComponentTransform().TransformPosition(Arms[FocusSide].end)-GetActorLocation();
    }
    for(int I=0;I<FigureRest.Num();++I){
        const V P=FigureRest[I],N=FigureNormals[I];
        const int J=P.Y>0?1:0;
        const double Chest=DzMelee::smooth((P.Z-83.)/39.);
        V Pos=FMath::Lerp(BasePose(P),Spine(P),Chest);
        V Normal=FMath::Lerp(Pelvis.RotateVector(N),Torso.RotateVector(N),Chest);
        if(P.Z>143. && FMath::Abs(P.Y)<15.){
            const double AimWeight=DzMelee::smooth((P.Z-143.)/11.)*DzMelee::smooth((15.-FMath::Abs(P.Y))/5.);
            Pos=FMath::Lerp(Pos,NeckAt+Gaze.RotateVector(P-Neck),AimWeight);
            Normal=FMath::Lerp(Normal,Gaze.RotateVector(N),AimWeight);
        }
        if(P.Z<94.)Legs[J].skin(P,N,DzMelee::smooth((94.-P.Z)/16.),Pos,Normal,true);
        // Keep the belt and robe out of the sleeves at waist height.
        const double ArmEdge=23.-8.*DzMelee::smooth((P.Z-113.)/17.);
        const double ArmWeight=DzMelee::smooth((FMath::Abs(P.Y)-ArmEdge)/9.)*DzMelee::smooth((P.Z-84.)/6.);
        if(ArmWeight>0)Arms[J].skin(P,N,ArmWeight,Pos,Normal,false);
        if(ArmWeight>.95){
            // Terminate the original hand inside the new wrist.
            const auto& ArmPose=Arms[J];
            const V Along=(ArmPose.end-ArmPose.joint).GetSafeNormal();
            const auto Tip=V::DotProduct(Pos-ArmPose.end,Along);
            if(Tip>-13.)Pos=FMath::Lerp(Pos,ArmPose.end-Along*7.7,DzMelee::smooth((Tip+13.)/5.));
        }
        FigurePos[I]=Pos;FigureN[I]=Normal;
    }
    Figure->UpdateMeshSection(0,FigurePos,FigureN,TArray<FVector2D>(),FigureColors,TArray<FProcMeshTangent>());
    // One section per equipment slot. Topology changes only when the item changes.
    for(int32 PartIndex=0;PartIndex<8;++PartIndex){
        const bool CasePart=PartIndex==7;
        const bool Hands=PartIndex==6;
        const auto GearItem=Inventory->WornId(CasePart?1:Hands?4:PartIndex);
        const int32 Tier=SurvivalInventory::HarnessKind(GearItem);
        const int32 Section=PartIndex+1;
        if(CasePart?!HasBlade:(Tier<0 && !Hands)){
            if(HarnessShown[PartIndex])Figure->ClearMeshSection(Section);
            HarnessShown[PartIndex]=0;
            continue;
        }
        const int32 RegionId=SurvivalInventory::HarnessRank(GearItem);
        const int32 SuitId=SurvivalInventory::Historical(GearItem);
        const int32 CutId=SuitId>=0?0:Inventory->ArmourCutIndex();
        const int32 MeshKey=CasePart?8192+ScabbardId:int(GearItem)+CutId*512+(Hands?4096:0);
        const auto& Pigments=SuitId>=0?DzHarness::finishes[SuitId]:RegionId<0?DzHarness::colours[Tier<0?0:Tier]:DzForge::Sets[RegionId];
        DzHarness::Mesh Digits;
        if(Hands){
            Digits.vertices.reserve(4000);
            Digits.indices.reserve(22000);
            for(int J=0;J<2;++J){
                const auto& LimbPose=Arms[J];
                const V D=(LimbPose.end-LimbPose.joint).GetSafeNormal();
                const bool ShieldHand=!J && bShieldShown;
                const bool Holding=ShieldHand || BothHands || Bow || (J && !Empty);
                auto GripPose=DzWrist::melee(Kind,Load,Hit,Follow,Sign,!J);
                if(ShieldHand){
                    GripPose.turn=-5.*Brace+9.*Recoil;
                    GripPose.pressure=FMath::Clamp(.38+.45*Brace+.4*Recoil,0.,1.);
                }else if(Bow){
                    GripPose=J?ArchPose.fingers:DzWrist::Pose{};
                    if(J && Feeding){
                        GripPose.hook=Feed.grasp;
                        GripPose.shaftGrip=Feed.grasp*(1.-Feed.turn);
                        GripPose.turn=0.;
                    }
                    if(!J){
                        GripPose.pressure=.36+.55*ArchPose.pull/34.;
                        GripPose.turn=3.*ArchPose.pull/34.-6.*ArchPose.fingers.open;
                    }
                }else if(!Holding)GripPose=DzWrist::Pose{};
                const double Grasp=ShieldHand?Sequence.shieldGrip():J && HasBlade?Sequence.grip():1.;
                const double Curl=Holding?.12+.88*Grasp:Empty?Gait.battle:.16;
                const double HandSide=J?1.:-1.;
                V X=D,Y=V::VectorPlaneProject(V::RightVector*HandSide,D).GetSafeNormal();
                if(Y.IsNearlyZero())Y=V::ForwardVector;
                V Z=V::CrossProduct(X,Y)*HandSide;
                if(Holding){
                    Z=ShieldHand?TiltShield.RotateVector(V::UpVector):Bow?Aim.RotateVector(V::UpVector):GripAxis;
                    X=ShieldHand?TiltShield.RotateVector(V::ForwardVector):Bow?Aim.RotateVector(V::ForwardVector):V::VectorPlaneProject(D,Z).GetSafeNormal();
                    if(X.IsNearlyZero())X=V::CrossProduct(V::RightVector,Z).GetSafeNormal();
                    if(Bow && J){
                        // Hold the shaft across the palm while drawing it out.
                        // Turn the wrist toward the string only after clearing the case.
                        const V Across=V::VectorPlaneProject(D,CaseUp)+V::ForwardVector*.75;
                        const FQuat PickupFrame=FRotationMatrix::MakeFromZX(CaseUp,Across).ToQuat();
                        const FQuat Relaxed=FQuat::FindBetweenNormals(ArrowForward,D)*Aim;
                        const FQuat LiftFrame=FQuat::Slerp(Relaxed,PickupFrame,Feed.reach);
                        const FQuat HandFrame=Feeding?FQuat::Slerp(LiftFrame,Aim,Feed.turn):
                            FQuat::Slerp(Aim,Relaxed,Feed.rest);
                        X=HandFrame.RotateVector(V::ForwardVector);
                        Z=HandFrame.RotateVector(V::UpVector);
                    }
                    if(Grasp<1.){
                        const auto RestFrame=FRotationMatrix::MakeFromXY(D,Y*HandSide).ToQuat();
                        const auto OnHandle=FRotationMatrix::MakeFromZX(Z,X).ToQuat();
                        const auto WristFrame=FQuat::Slerp(RestFrame,OnHandle,ShieldHand?Sequence.shieldReach():Sequence.reach());
                        X=WristFrame.RotateVector(V::ForwardVector);
                        Z=WristFrame.RotateVector(V::UpVector);
                    }
                    X=X.RotateAngleAxis(GripPose.turn,Z);
                    Y=V::CrossProduct(Z,X)*HandSide;
                }
                const auto First=Digits.vertices.size();
                const auto SkinTone=SurvivalAvatar::Shades[0][Look.Value[SurvivalAvatar::Skin]];
                DzHands::build(Digits,Curl,Tier,SkinTone,Pigments,GripPose);
                // Rotate cross sections into the forearm instead of flattening
                // them onto its normal plane at a bent wrist.
                const FQuat WristTurn=FQuat::FindBetweenNormals(X,D);
                const V WristY=WristTurn.RotateVector(Y),WristZ=WristTurn.RotateVector(Z);
                for(auto K=First;K<Digits.vertices.size();++K){
                    auto& Q=Digits.vertices[K].pos;
                    const V Offset=X*Q.x+Y*Q.y+Z*Q.z;
                    const V Wrist=FMath::Lerp(Offset,D*Q.x+WristY*Q.y+WristZ*Q.z,DzMelee::smooth((-Q.x-2.5)/6.));
                    const V Point=LimbPose.end+Wrist;
                    Q={Point.X,Point.Y,Point.Z};
                }
            }
        }
        const auto& Shape=CasePart?DzCarry::scabbard(ScabbardId):Hands?Digits:SuitId>=0?DzHarness::historicalModel(SuitId,PartIndex):DzHarness::styledModel(Tier,PartIndex,RegionId,CutId);
        const bool Create=HarnessShown[PartIndex]!=MeshKey;
        const double FitWidth=1.+.021*(Look.Value[SurvivalAvatar::Build]-4);
        const auto Place=[&](DzForge::V Q)->V{
            if(CasePart)return CaseOrigin+SheathFrame.RotateVector(V(Q.x,Q.y,Q.z));
            if(Hands)return V(Q.x,Q.y,Q.z);
            if(PartIndex==5){
                Q=DzHarness::drape(Q,Tier,Gait.clock,HarnessWind,Rate*(.38+.62*Gait.run),
                    DemoWet,DemoSnow,Vel.Y*Rate);
                const double Drop=FMath::Clamp((140.-Q.z)/70.,0.,1.);
                V D=Spine(V(Q.x*FitWidth,Q.y,Q.z));
                D.X-=Drop*(13.*Low+7.*Rate+5.*Land);
                D.Z+=Drop*(17.*Low+8.*Land);
                return D;
            }
            const V P(Q.x,Q.y,Q.z);
            if(PartIndex==0)return NeckAt+Gaze.RotateVector(P-Neck);
            if(PartIndex==1){
                const double Hem=DzMelee::smooth((94.-Q.z)/18.);
                const double Width=FitWidth+.014*(Look.Value[SurvivalAvatar::Shoulders]-4);
                const V Adjusted(Q.x*FMath::Lerp(FitWidth,1.0,Hem),Q.y*FMath::Lerp(Width,1.0,Hem),Q.z);
                V ClothPos=FMath::Lerp(BasePose(Adjusted),Spine(Adjusted),DzMelee::smooth((Q.z-83.)/39.));
                if(Hem>0.){
                    const auto& Thigh=Legs[Q.y>0?1:0];
                    const double SwingWeight=Hem*DzMelee::smooth(FMath::Abs(Q.y)/10.);
                    const V LegOffset=Thigh.start+Thigh.upper.RotateVector(Adjusted-Thigh.a)-BasePose(Adjusted);
                    ClothPos+=LegOffset*(.67*SwingWeight);
                    ClothPos.Z+=Hem*(Low*5.+3.*Rate);
                }
                return ClothPos;
            }
            const int32 SideId=Q.y>0?1:0;
            const auto& Leg=Legs[SideId];
            if(PartIndex==2 || PartIndex==3){
                V Fitted=BasePose(P),OutNormal=V::UpVector;
                Leg.skin(P,V::UpVector,DzMelee::smooth((94.-P.Z)/16.),Fitted,OutNormal,true);
                return Fitted;
            }
            const auto& Forearm=Arms[SideId];
            const V LocalPoint(Q.x,Q.y-(SideId?10.:-10.),Q.z);
            return Forearm.end+FQuat::FindBetweenNormals(V::UpVector,(Forearm.joint-Forearm.end).GetSafeNormal()).RotateVector(LocalPoint);
        };
        TArray<V> Vert,Norm;
        TArray<FColor> Tint;
        TArray<int32> Tris;
        // Smooth in posed space so folds, weather and light follow the animated surface.
        const int32 Num=int32(Shape.vertices.size());
        Vert.SetNumUninitialized(Num*2);
        Norm.Init(V::ZeroVector,Num*2);
        Tint.SetNumUninitialized(Num*2);
        if(Create)Tris.Reserve(int32(Shape.indices.size())*2);
        for(int32 I=0;I<Num;++I){
            Vert[I]=Place(Shape.vertices[I].pos);
            Vert[I+Num]=Vert[I];
        }
        for(int32 I=0;I<int32(Shape.indices.size());I+=3){
            const int32 A=Shape.indices[I],B=Shape.indices[I+1],C=Shape.indices[I+2];
            const V FaceNormal=V::CrossProduct(Vert[B]-Vert[A],Vert[C]-Vert[A]);
            Norm[A]+=FaceNormal; Norm[B]+=FaceNormal; Norm[C]+=FaceNormal;
            if(Create){
                Tris.Add(A);Tris.Add(C);Tris.Add(B);
                Tris.Add(A+Num);Tris.Add(B+Num);Tris.Add(C+Num);
            }
        }
        for(int32 I=0;I<Num;++I){
            if(!Norm[I].Normalize())Norm[I]=V::UpVector;
            Norm[I+Num]=-Norm[I];
            const auto Dye=Tier<0?Shape.vertices[I].dye:DzHarness::tint(Shape.vertices[I].dye,Pigments,Inventory->FabricIndex(),Inventory->TrimIndex());
            const auto Surface=FLinearColor::FromSRGBColor(FColor((Dye>>16)&255,(Dye>>8)&255,Dye&255,255));
            for(int32 J:{I,I+Num}){
                const float Frost=float(DemoSnow*FMath::Max(0.,Norm[J].Z)*.65);
                const auto Shaded=FMath::Lerp(Surface*float(1.-DemoWet*.31),FLinearColor(.8f,.9f,1.f),Frost);
                Tint[J]=Shaded.ToFColor(false);Tint[J].A=255;
            }
        }
        if(Create){
            Figure->CreateMeshSection(Section,Vert,Tris,Norm,TArray<FVector2D>(),Tint,TArray<FProcMeshTangent>(),false);
            Figure->SetMaterial(Section,SurvivalArt::Find(TEXT("AvatarV1")));
            HarnessShown[PartIndex]=MeshKey;
        }else Figure->UpdateMeshSection(Section,Vert,Norm,TArray<FVector2D>(),Tint,TArray<FProcMeshTangent>());
    }
    FigureArmour->SetVisibility(SurvivalInventory::LocalMail(Plate));
    FigureArmour->SetRelativeTransform(FTransform(Torso,Spine(V::ZeroVector),V(1./Unit)));
    if(FigureItem!=int(W)){
        FigureItem=int(W);FigureChainSettled=false;
        if(Local){
            DzForge::Archery(*FigureWeapon,0,Rank,DzForge::ArchPart::Bow);
            DzForge::Archery(*FigureArrow,0,Rank,DzForge::ArchPart::Shaft);
        }else if(Forged)DzForge::Weapon(*FigureWeapon,0,W);
        else if(!Empty && !Flail){
            FigureTool->SetStaticMesh(nullptr);
            SurvivalArt::ApplyEquipment(*FigureTool,W,V::ZeroVector,FRotator::ZeroRotator,W==Item::StoneSpear?1.42:1.,Bow);
            // Preserve the imported edge direction and signed grip alignment.
            FigureAlignment=FigureTool->GetRelativeRotation().Quaternion();
            if(Bow)FigureShaft->SetStaticMesh(NockedArrow->GetStaticMesh());
        }
    }
    const V LocalR=HasBlade && Sequence.time<=.71?DrawGrip:Arms[1].end;
    const V LocalL=bShieldShown && Sequence.time<=.74?RearGrip:Arms[0].end;
    const bool StyledShield=SurvivalInventory::LocalShield(ShieldGuard.gear);
    FigureShield->SetVisibility(bShieldShown && !StyledShield);
    FigureBuckler->SetVisibility(bShieldShown && StyledShield);
    if(bShieldShown && StyledShield){
        if(FigureShieldId!=int32(ShieldGuard.gear)){
            FigureShieldId=int32(ShieldGuard.gear);
            DzForge::Shield(*FigureBuckler,0,ShieldGuard.gear);
        }
        FigureBuckler->SetRelativeLocationAndRotation(LocalL+TiltShield.RotateVector(V(9,0,0)),TiltShield);
    }else if(bShieldShown && FigureShield->GetStaticMesh()){
        const auto TurnShield=TiltShield*ShieldAlignment;
        const V Offset=FigureShield->GetStaticMesh()->GetBounds().Origin*FigureShield->GetRelativeScale3D();
        FigureShield->SetRelativeLocationAndRotation(LocalL+TiltShield.RotateVector(V(9,0,0))-TurnShield.RotateVector(Offset),TurnShield);
    }
    FigureWeapon->SetVisibility(Local || Forged || Flail);
    FigureTool->SetVisibility(!Empty && !Local && !Forged && !Flail && FigureTool->GetStaticMesh());
    const bool ShowShaft=Bow && AmmoSlot(W)!=INDEX_NONE && (Draw || BowPhase==DzCombat::Phase::Idle);
    FigureShaft->SetVisibility(ShowShaft && !Local);
    FigureArrow->SetVisibility(ShowShaft && Local);
    FigureUpper->SetVisibility(Bow && (Local || Draw || LooseString));
    FigureLower->SetVisibility(Bow && (Local || Draw || LooseString));
    BowCase->SetVisibility(Local);
    BackQuiver->SetVisibility(Bow && !Local);
    if(Bow){
        const auto Back=Figure->GetComponentTransform();
        const auto Q=Back.GetRotation()*CaseFrame*FRotator(0,Local?180.:90.,0).Quaternion();
        auto* Quiver=Local?static_cast<USceneComponent*>(BowCase.Get()):static_cast<USceneComponent*>(BackQuiver.Get());
        Quiver->SetWorldTransform(FTransform(Q,Back.TransformPosition(CaseBase),V(Unit*(Local?.86:1.))));
        if(Local)FigureWeapon->SetRelativeLocationAndRotation(LocalL,Aim);
        else{
            FigureTool->SetStaticMesh((Draw || LooseString)?DrawStave.Get():RestBow.Get());
            FigureTool->SetRelativeLocationAndRotation(LocalL,Aim*FRotator(0,180,0).Quaternion());
        }
        const auto Tail=Draw && !Feeding?LocalR:LocalL-Aim.RotateVector(V(DrawDepth+ArchPose.vibration,0,0));
        const V FlightAxis=Feeding?TravelAxis:Draw?(LocalL-Tail).GetSafeNormal():-CaseUp;
        // The hand slides from below the feathers to the nock before the string moves.
        const V ShaftStart=Draw?(Feeding?FMath::Lerp(Pickup,LocalR,Feed.grasp)-FlightAxis*(16.*(1.-Feed.carry)):Tail):
            Pickup+CaseUp*16.;
        const auto ShaftAim=FlightAxis.Rotation().Quaternion();
        if(ShowShaft && Local)FigureArrow->SetRelativeLocationAndRotation(ShaftStart,ShaftAim);
        if(ShowShaft && !Local)FigureShaft->SetRelativeLocationAndRotation(ShaftStart+FlightAxis*38.,ShaftAim);
        for(auto* Line:{FigureUpper.Get(),FigureLower.Get()}){
            const bool Top=Line==FigureUpper.Get();
            const auto Tip=LocalL+Aim.RotateVector(Local?DzForge::BowTip(Rank,Top):V(-18,0,Top?63.:-63.));
            const auto Axis=Tip-Tail;
            Line->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(Axis).ToQuat(),(Tail+Tip)*.5,V(.005,.005,Axis.Size()/100.)));
        }
    }else if(Flail || Forged){
        if(Flail && (Active || !FigureChainSettled)){
            DzForge::ChainMesh(*FigureWeapon,Swing.load,Hit,Swing.follow);
            FigureChainSettled=!Active;
        }
        FigureWeapon->SetRelativeLocationAndRotation(LocalR,WeaponRot);
    }else if(!Empty && FigureTool->GetStaticMesh()){
        const auto Grip=SurvivalEquipmentVisual::GripFor(W);
        const auto Bounds=FigureTool->GetStaticMesh()->GetBounds();
        const auto Center=LocalR-WeaponRot.RotateVector(V(Grip.X,0,W==Item::StoneSpear?-48.:Grip.Z));
        const auto Rotation=WeaponRot*FigureAlignment;
        FigureTool->SetRelativeLocationAndRotation(Center-Rotation.RotateVector(Bounds.Origin*FigureTool->GetRelativeScale3D()),Rotation);
    }
    return true;
}
