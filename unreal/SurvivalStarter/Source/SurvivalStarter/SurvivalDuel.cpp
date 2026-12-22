#include "SurvivalCharacter.h"
#include "SurvivalBrood.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalSceneryActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

/** Only the local, living fighter can start attacks in the valley. */
SurvivalInventory::Item ASurvivalCharacter::CombatWeapon() const
{
    using SurvivalInventory::Item;
    if(!Valley.IsValid() || GetNetMode()!=NM_Standalone || !IsLocallyControlled() ||
       !Inventory || !Vitals || Vitals->GetVitals().Health<=0 || ActiveWeaponSlot<0 ||
       bStartingStyle || bClimbing || RidingDemo || WalkDemo || MenuVisible || bBuildMode ||
       bInventoryOpen || bTownPanel || bJournalOpen || Atlas) return Item::None;
    const auto W=static_cast<Item>(Inventory->GetWorn(ActiveWeaponSlot));
    return SurvivalInventory::IsWeapon(W)?W:Item::None;
}

/** Find ground in front of the camera. Never replace an active enemy. */
void ASurvivalCharacter::StartDuel()
{
    if(!Valley.IsValid() || DuelTarget.IsValid() || !Inventory || !Controller) return;
    if(CombatWeapon()==SurvivalInventory::Item::None){
        Inventory->SetNotice(TEXT("Wybierz broń klawiszem 7 lub 8"));return;
    }
    const FVector Origin=GetActorLocation();
    const FVector Aim=Origin+GetControlRotation().Vector().GetSafeNormal2D()*1250.;
    FHitResult Floor;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(DuelFloor),false,this);
    if(!GetWorld()->LineTraceSingleByChannel(Floor,Aim+FVector(0,0,350),Aim-FVector(0,0,700),ECC_Visibility,Query)
       || Floor.ImpactNormal.Z<.72 || FMath::Abs(Floor.ImpactPoint.Z-Origin.Z)>340.){
        Inventory->SetNotice(TEXT("Znajdź otwarty teren"));return;
    }
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
    const FVector Site=Floor.ImpactPoint+FVector(0,0,65);
    const auto Facing=(Origin-Site).GetSafeNormal2D().Rotation();
    DuelTarget=GetWorld()->SpawnActor<ASurvivalBrood>(ASurvivalBrood::StaticClass(),Site,Facing,Params);
    if(!DuelTarget.IsValid() || !SpiderVisible()){
        if(DuelTarget.IsValid()) DuelTarget->Destroy();
        DuelTarget.Reset();Inventory->SetNotice(TEXT("Przeszkoda na drodze. Zmień kierunek"));return;
    }
    Attack={};HeldNode.Reset();Guarding=false;GuardTime=0;
    Inventory->SetNotice(TEXT("LPM atak / przytrzymaj i puść łuk   |   PPM tarcza"));
}

/** Use existing resources without changing inventory save identifiers. */
int32 ASurvivalCharacter::AmmoSlot(SurvivalInventory::Item Weapon) const
{
    using SurvivalInventory::Item;
    const Item Ammo=DzCombat::Ammunition(Weapon);
    for(int32 I=0;I<SurvivalInventory::Slots;++I)
        if(Inventory->GetSlot(I).Type==Ammo && Inventory->GetSlot(I).Count>0) return I;
    return INDEX_NONE;
}

/** Consume the click during duels so gathering cannot also fire. */
bool ASurvivalCharacter::TryCombat()
{
    if(!DuelTarget.IsValid()) return false;
    const auto W=CombatWeapon();
    if(W==SurvivalInventory::Item::None) return false;
    HeldNode.Reset();
    if(MissileLife>0){Inventory->SetNotice(TEXT("Pocisk w locie"));return true;}
    if(Guarding || StrokeState.Pending || Attack.Mode!=DzCombat::Phase::Idle) return true;
    if(DzCombat::Stats(W).Reach==0 && AmmoSlot(W)==INDEX_NONE){
        Inventory->SetNotice(W==SurvivalInventory::Item::HuntingBow?TEXT("Potrzebujesz gałęzi"):TEXT("Potrzebujesz kamienia"));
        return true;
    }
    if(!Attack.Begin(W,Vitals->Vitals.Stamina)) Inventory->SetNotice(TEXT("Brak wytrzymałości"));
    else Vitals->OnVitalsUpdated.Broadcast();
    return true;
}

/** A solid obstacle between the two combatants blocks both directions. */
bool ASurvivalCharacter::SpiderVisible() const
{
    if(!DuelTarget.IsValid()) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(DuelSight),false,this);
    Query.AddIgnoredActor(DuelTarget.Get());
    return !GetWorld()->LineTraceTestByChannel(GetActorLocation(),DuelTarget->GetActorLocation(),ECC_Visibility,Query);
}

/** Grant the reward once and clean up the local encounter. */
void ASurvivalCharacter::HitSpider(float Damage)
{
    if(!DuelTarget.IsValid()) return;
    if(!DuelTarget->Brain.Hurt(Damage)){
        Inventory->SetNotice(FString::Printf(TEXT("Trafienie  −%d"),FMath::RoundToInt(Damage)));return;
    }
    DuelTarget->Destroy();DuelTarget.Reset();
    const int32 Gold=Inventory->AddItem(ESurvivalItem::Gold,1);
    Inventory->SetNotice(Gold?TEXT("Pająk pokonany   +1 złoto"):TEXT("Pająk pokonany   Plecak pełny"));
}

/** Start the arrow at the eye to match the first-person reticle. */
void ASurvivalCharacter::FireMissile(int32 Slot)
{
    if(Slot==INDEX_NONE || !Inventory->RemoveItem(Slot,1)){
        Vitals->Vitals.Stamina+=DzCombat::Stats(Attack.Equipped).Cost;return;
    }
    MissileDamage=DzCombat::Impact(Attack.Equipped,Attack.Power);
    MissileVelocity=FollowCamera->GetForwardVector()*DzCombat::Speed(Attack.Equipped,Attack.Power);
    MissileLife=3.f;
    Missile->SetWorldLocationAndRotation(FollowCamera->GetComponentLocation(),MissileVelocity.Rotation());
    Missile->SetWorldScale3D(Attack.Equipped==SurvivalInventory::Item::HuntingBow?FVector(.52,.018,.018):FVector(.065));
    Missile->SetVisibility(true);
}

/** Integrate gravity in small swept segments so fast arrows cannot jump over cover. */
void ASurvivalCharacter::TickMissile(float Dt)
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(DuelShot),false,this);
    while(Dt>0 && MissileLife>0){
        const float Step=FMath::Min(Dt,1.f/60.f);
        Dt-=Step;MissileLife-=Step;
        const FVector A=Missile->GetComponentLocation(),Gravity(0,0,GetWorld()->GetGravityZ());
        const FVector B=A+MissileVelocity*Step+FVector(0,0,DzCombat::Drop(Gravity.Z,Step));
        MissileVelocity+=Gravity*Step;
        FHitResult Hit;
        if(GetWorld()->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(2.f),Query)){
            MissileLife=0;
            if(Hit.GetActor()==DuelTarget.Get()) HitSpider(MissileDamage);
            else Inventory->SetNotice(TEXT("Pocisk trafił w przeszkodę"));
        }else Missile->SetWorldLocationAndRotation(B,MissileVelocity.Rotation());
    }
    if(MissileLife<=0) Missile->SetVisibility(false);
}

/** Lock facing during the tell so stepping aside can evade the bite. */
void ASurvivalCharacter::TickSpider(float Dt)
{
    auto* Enemy=DuelTarget.Get();
    const FVector Gap=GetActorLocation()-Enemy->GetActorLocation();
    const FVector Dir=Gap.GetSafeNormal2D();
    if(!Enemy->Brain.Telegraph) Enemy->SetActorRotation(Dir.Rotation());
    const float Dot=FVector::DotProduct(Dir,Enemy->GetActorForwardVector());
    const auto Move=Enemy->Brain.Think(Dt,Gap.Size(),Dot,SpiderVisible());
    Enemy->PoseLegs(Dt);
    if(Move==DzCombat::Intent::Chase){
        Enemy->AddMovementInput(Dir,1.f,true);
        return;
    }
    Enemy->GetCharacterMovement()->StopMovementImmediately();
    if(Move!=DzCombat::Intent::Bite) return;
    const float Facing=FVector::DotProduct(-Dir,GetControlRotation().Vector().GetSafeNormal2D());
    const int32 Loss=DzCombat::Defend(Facing,Guarding,GuardTime,Vitals->Vitals.Stamina);
    if(Loss>0) Vitals->ApplySurvivalDamage(Loss);
    else {Enemy->Brain.Delay=2.2f;Vitals->OnVitalsUpdated.Broadcast();}
    Inventory->SetNotice(Loss==0?TEXT("Parada! Kontratak"):Loss==4?TEXT("Blok  −4 HP"):TEXT("Ugryzienie  −22 HP"));
}

/** Drive a single encounter, with no global actor search or per-frame spawning. */
void ASurvivalCharacter::TickDuel(float Dt)
{
    if(!DuelTarget.IsValid() && !Guarding && MissileLife<=0 && Attack.Mode==DzCombat::Phase::Idle) return;
    if(!DuelTarget.IsValid() || !Vitals || Vitals->GetVitals().Health<=0 ||
       GetDistanceTo(DuelTarget.Get())>4500.f){
        if(DuelTarget.IsValid()) DuelTarget->Destroy();
        DuelTarget.Reset();Guarding=false;Attack={};MissileLife=0;Missile->SetVisibility(false);return;
    }
    auto* Player=Cast<APlayerController>(Controller);
    if(!Player) return;
    const auto W=CombatWeapon();
    Guarding=bShieldShown && DzCombat::Stats(W).Reach>0 && Attack.Mode==DzCombat::Phase::Idle &&
        Player->IsInputKeyDown(EKeys::RightMouseButton);
    GuardTime=Guarding?GuardTime+Dt:0;
    if(MissileLife>0) TickMissile(Dt);
    if(!DuelTarget.IsValid()) return;
    const int32 Ammo=Attack.Mode==DzCombat::Phase::Draw && MissileLife<=0?AmmoSlot(W):INDEX_NONE;
    const auto Result=Attack.Step(Dt,W,Player->IsInputKeyDown(EKeys::LeftMouseButton),Ammo!=INDEX_NONE,Vitals->Vitals.Stamina);
    if(Result==DzCombat::Event::Fire){FireMissile(Ammo);Vitals->OnVitalsUpdated.Broadcast();}
    if(Result==DzCombat::Event::Strike){
        const auto S=DzCombat::Stats(W);
        const FVector Delta=DuelTarget->GetActorLocation()-GetActorLocation();
        const float Aim=FVector::DotProduct(Delta.GetSafeNormal(),GetControlRotation().Vector());
        if(DzCombat::StrikeHits(W,Delta.Size(),Aim,SpiderVisible())) HitSpider(S.Damage);
        else Inventory->SetNotice(TEXT("Pudło"));
    }
    if(DuelTarget.IsValid()) TickSpider(Dt);
}

/** Offset the existing hand pose and lift the off-hand shield smoothly. */
void ASurvivalCharacter::PoseCombat(float Dt)
{
    const float Old=ShieldLift;
    ShieldLift=FMath::FInterpConstantTo(Old,Guarding?1.f:0.f,Dt,8.f);
    if(Old!=ShieldLift && bShieldShown) OffhandShield->AddRelativeLocation(FVector(-8,26,23)*(ShieldLift-Old));
    if(!DuelTarget.IsValid() || Attack.Mode==DzCombat::Phase::Idle) return;
    const auto S=DzCombat::Stats(Attack.Equipped);
    if(Attack.Mode==DzCombat::Phase::Draw){
        ToolRoot->AddRelativeLocation(FVector(-14,-16,11)*Attack.Power);return;
    }
    if(S.Reach<=0) return;
    const float Stroke=Attack.Mode==DzCombat::Phase::Windup?Attack.Time/S.Contact:1.f-Attack.Time/S.Recovery;
    ToolRoot->AddRelativeLocation(FVector(17,-26,9)*Stroke);
    ToolRoot->AddRelativeRotation(FRotator(-14,-18,-27)*Stroke);
}

/** Show health, draw percentage and a readable warning before contact. */
FString ASurvivalCharacter::DuelLabel() const
{
    if(!DuelTarget.IsValid()) return FString();
    const auto& Brain=DuelTarget->Brain;
    FString State=Guarding?TEXT("TARCZA"):TEXT("LPM — atak");
    if(Attack.Mode==DzCombat::Phase::Draw) State=FString::Printf(TEXT("Naciąg %d%%"),FMath::RoundToInt(100*Attack.Power));
    if(Brain.Telegraph) State=TEXT("UWAGA! Ugryzienie");
    return FString::Printf(TEXT("Pająk   %d / 105 HP     %s"),FMath::CeilToInt(Brain.Health),*State);
}
