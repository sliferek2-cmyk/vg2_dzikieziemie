#include "SurvivalEcology.h"
#include "SurvivalMelee.h"
#include "SurvivalCharacter.h"
#include "SurvivalNocking.h"
#include "SurvivalBrood.h"
#include "SurvivalHarvestActor.h"
#include "SurvivalForgeView.h"
#include "ProceduralMeshComponent.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalSceneryActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "InputCoreTypes.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

/** Only the local, living fighter can start attacks in the valley. */
SurvivalInventory::Item ASurvivalCharacter::CombatWeapon() const
{
    using SurvivalInventory::Item;
    if(!Valley.IsValid() || GetNetMode()!=NM_Standalone || !IsLocallyControlled() ||
       !Inventory || !Vitals || Vitals->GetVitals().Health<=0 ||
       bStartingStyle || bClimbing || RidingDemo || MenuVisible || bBuildMode ||
       bInventoryOpen || bTownPanel || bJournalOpen || Atlas) return Item::None;
    if(ActiveWeaponSlot<0){
        if(EquippedTool==SurvivalHarvest::Tool::Hands)return Item::Fists;
        if(ActiveHarvestTool()==SurvivalHarvest::Tool::Axe)return Item::StoneAxe;
        return Item::None;
    }
    const auto W=static_cast<Item>(Inventory->GetWorn(ActiveWeaponSlot));
    return SurvivalInventory::IsWeapon(W)?W:Item::None;
}

/** Keep the current enemy immutable and ignore UI input. */
void ASurvivalCharacter::NextMonster()
{
    if(!Valley.IsValid() || DuelTarget.IsValid() || !Inventory || bInventoryOpen || MenuVisible ||
       bStartingStyle || bBuildMode || bClimbing || Atlas || bJournalOpen || bTownPanel) return;
    auto* PC=Cast<APlayerController>(Controller);
    const bool Back=PC && (PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift));
    const bool Skip=PC && (PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl));
    SelectedMonster=DzNight::cycle(SelectedMonster,(Back?-1:1)*(Skip?5:1));
    Inventory->SetNotice(FString::Printf(TEXT("%02d/%d   L — %s"),SelectedMonster+1,DzNight::Count,ASurvivalBrood::Title(SelectedMonster)));
}

/** Spawn on separate rays so one failed trace can roll the whole party back. */
ASurvivalBrood* ASurvivalCharacter::SpawnSentinel(int32 Rank)
{
    const FVector Origin=GetActorLocation();
    const FVector Aim=Origin+FRotator(0,GetControlRotation().Yaw+(1-Rank)*22.,0).Vector()*650.;
    FHitResult Floor;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SentinelFloor),false,this);
    if(!GetWorld()->LineTraceSingleByChannel(Floor,Aim+FVector(0,0,350),Aim-FVector(0,0,700),ECC_Visibility,Query)
       || Floor.ImpactNormal.Z<.72 || FMath::Abs(Floor.ImpactPoint.Z-Origin.Z)>340.)return nullptr;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
    const FVector Site=Floor.ImpactPoint+FVector(0,0,95);
    auto* Actor=GetWorld()->SpawnActor<ASurvivalBrood>(ASurvivalBrood::StaticClass(),Site,
        (Origin-Site).GetSafeNormal2D().Rotation(),Params);
    if(!Actor)return nullptr;
    if(!Actor->ConfigureSentinel(Rank) || !MonsterVisible(Actor)){Actor->Destroy();return nullptr;}
    return Actor;
}

/** Reserve extra transient indices, leaving the animal catalogue and dens untouched. */
void ASurvivalCharacter::StartSentinels()
{
    if(WildGroup.count)return;
    WildActors.SetNum(DzEco::Population+DzEco::Slots);
    for(int32 Rank=0;Rank<DzEco::Slots;++Rank){
        auto* Actor=SpawnSentinel(Rank);
        if(!Actor){
            LeaveWild(false);
            Inventory->SetNotice(TEXT("Potrzebne wolne miejsce dla trzech strażników"));return;
        }
        const int32 Index=DzEco::Population+Rank;
        WildActors[Index]=Actor;WildGroup.ids[Rank]=Index;++WildGroup.count;
    }
    WildDuel=WildGroup.ids[1];DuelTarget=WildActors[WildDuel];
    SwordChain={};ShieldBash={};BladeGuard={};PushedEnemy.Reset();
    DuelFeedback={};Attack={};HeldNode.Reset();ShieldGuard.lower();
    Inventory->SetNotice(TEXT("Trzej strażnicy • przełam gardę tarczą"));
}

/** Read the visible windup before any victim has taken damage. */
void ASurvivalCharacter::WarnSentinels()
{
    for(int32 I:WildGroup.ids)if(I>=DzEco::Population){
        auto* Enemy=WildActors[I].Get();
        if(!Enemy)continue;
        const FVector Delta=GetActorLocation()-Enemy->GetActorLocation();
        const bool Seen=Delta.SizeSquared()<=300.*300. &&
            FVector::DotProduct(Delta.GetSafeNormal2D(),Enemy->GetActorForwardVector())>=.5 && MonsterVisible(Enemy);
        Enemy->Sentinel.watch(Enemy->Brain,DzSentinel::sector(SwordCut,SwordSweep.sign),Seen);
    }
}

/** Find ground in front of the camera. Never replace an active enemy. */
void ASurvivalCharacter::StartDuel()
{
    if(!Valley.IsValid() || DuelTarget.IsValid() || !Inventory || !Controller) return;
    if(Training && Vitals && Vitals->GetVitals().Health<=0){PrepareArena();return;}
    if(CombatWeapon()==SurvivalInventory::Item::None){
        Inventory->SetNotice(TEXT("0 • pięści   5 • siekiera   7 / 8 • broń"));return;
    }
    const auto* Player=Cast<APlayerController>(Controller);
    if(Player && (Player->IsInputKeyDown(EKeys::LeftShift)||Player->IsInputKeyDown(EKeys::RightShift))){
        StartSentinels();return;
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
    if(!DuelTarget.IsValid() || !MonsterVisible()){
        if(DuelTarget.IsValid()) DuelTarget->Destroy();
        DuelTarget.Reset();Inventory->SetNotice(TEXT("Przeszkoda na drodze. Zmień kierunek"));return;
    }
    if(!DuelTarget->Configure(SelectedMonster)){
        DuelTarget->Destroy();DuelTarget.Reset();
        Inventory->SetNotice(TEXT("Brak modelu przeciwnika"));return;
    }
    SwordChain={};ShieldBash={};BladeGuard={};PushedEnemy.Reset();
    DuelFeedback={};
    Attack={};HeldNode.Reset();ShieldGuard.lower();
    Inventory->SetNotice(CombatWeapon()==DzCombat::Item::WoodenSword?
        TEXT("Strzałki + LPM • miecz   |   W + PPM + LPM • powalenie"):TEXT("Strzałki + LPM • kierunek   |   2× WASD • unik   |   Shift + ruch + LPM • wypad"));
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

DzFoot::Aim ASurvivalCharacter::ReadStrikeAim() const
{
    auto Held=[this](FKey A,FKey B,FKey C,FKey D){
        return CombatHeld(A)||CombatHeld(B)||CombatHeld(C)||CombatHeld(D);
    };
    return DzFoot::select(
        Held(EKeys::Left,EKeys::NumPadFour,EKeys::NumPadOne,EKeys::NumPadSeven),
        Held(EKeys::Right,EKeys::NumPadSix,EKeys::NumPadThree,EKeys::NumPadNine),
        Held(EKeys::Down,EKeys::NumPadTwo,EKeys::NumPadOne,EKeys::NumPadThree),
        Held(EKeys::Up,EKeys::NumPadEight,EKeys::NumPadSeven,EKeys::NumPadNine));
}

/** Sample direction once per attack and continuously while guarding. */
DzFinish::Cut ASurvivalCharacter::SwordDirection() const
{
    const auto* PC=Cast<APlayerController>(Controller);
    return PC?DzFinish::select(CombatHeld(EKeys::Left),CombatHeld(EKeys::Right),
        CombatHeld(EKeys::Down),CombatHeld(EKeys::Up)):DzFinish::Cut::Auto;
}

/** One guard owns the contact. PPM retains its existing shield priority unless MMB is held. */
void ASurvivalCharacter::TickDefense(float Dt)
{
    const auto* PC=Cast<APlayerController>(Controller);
    const auto W=CombatWeapon();
    const bool Free=PC && !bInventoryOpen && !bBuildMode && !bClimbing && !RidingDemo &&
        !MenuVisible && !HeroSheetOpen && !bTownPanel && !Atlas && !bJournalOpen &&
        !ShieldBash.active && Evasion.remaining<=0;
    const bool Button=CombatHeld(EKeys::RightMouseButton);
    const bool Sword=Free && DuelTarget.IsValid() && Attack.Mode==DzCombat::Phase::Idle &&
        W==DzCombat::Item::WoodenSword && (CombatHeld(EKeys::MiddleMouseButton) || (!bShieldShown && Button));
    BladeGuard.update(Sword,Sword?SwordDirection():DzFinish::Cut::Auto,Dt);
    ShieldGuard.update(Button,Free && !Sword && bShieldShown && DzCombat::Stats(W).Reach>0 &&
        DzFoot::canBreak(Attack),Dt);
    if(ShieldGuard.held && Attack.Mode==DzCombat::Phase::Recover){
        Attack={};SwordSweep.open=false;
    }
}

/** Front attacks use height, side attacks use the attacker's actual camera bearing. */
DzFinish::Cut ASurvivalCharacter::IncomingSector(const ASurvivalBrood* Enemy) const
{
    const FVector Local=FRotator(0,GetControlRotation().Yaw,0).UnrotateVector(
        (Enemy->GetActorLocation()-GetActorLocation()).GetSafeNormal2D());
    return DzBlade::incoming(float(Local.X),float(Local.Y),Enemy->Brain.high);
}

/** Show the same direction during the tell that the guard checks on impact. */
FString ASurvivalCharacter::SectorWarning(const ASurvivalBrood* Enemy) const
{
    const TCHAR* Label=TEXT("POZA GARDĄ");
    switch(IncomingSector(Enemy)){
    case DzFinish::Cut::Left:Label=TEXT("Z LEWEJ");break;
    case DzFinish::Cut::Right:Label=TEXT("Z PRAWEJ");break;
    case DzFinish::Cut::Up:Label=TEXT("Z GÓRY");break;
    case DzFinish::Cut::Down:Label=TEXT("Z DOŁU");break;
    default:break;
    }
    if(ShieldGuard.held){
        const bool Front=IncomingSector(Enemy)!=DzFinish::Cut::Auto;
        const TCHAR* Cover=!Front?TEXT("ODWRÓĆ SIĘ"):Vitals->GetVitals().Stamina<ShieldGuard.cost(Enemy->Brain.profile())?
            TEXT("BRAK ENERGII"):ShieldGuard.armed?TEXT("PARADA"):TEXT("BLOK");
        return FString::Printf(TEXT("ATAK • %s   |   %s"),Label,Cover);
    }
    return FString::Printf(TEXT("ATAK • %s   |   %s"),Label,Enemy->Warning());
}

/** Consume the click during duels so gathering cannot also fire. */
bool ASurvivalCharacter::TryCombat()
{
    if(PlayerFall.active || DefeatView>0)return true;
    const auto W=CombatWeapon();
    if(!DuelTarget.IsValid() && !SurvivalInventory::IsBow(W))return false;
    if(W==SurvivalInventory::Item::None) return false;
    HeldNode.Reset();
    if(MissileLife>0){Inventory->SetNotice(TEXT("Pocisk w locie"));return true;}
    if(Evasion.remaining>0 || ShieldBash.active || StrokeState.Pending || Attack.Mode!=DzCombat::Phase::Idle)return true;
    auto* PC=Cast<APlayerController>(Controller);
    if(W==DzCombat::Item::WoodenSword && PC && (CombatHeld(EKeys::MiddleMouseButton) ||
        (!bShieldShown && CombatHeld(EKeys::RightMouseButton))))return true;
    if(bShieldShown && PC && CombatHeld(EKeys::RightMouseButton)){
        if(ShieldGuard.broken>0)return true;
        if(ShieldBash.begin(Vitals->Vitals.Stamina)){
            HeavyShield=CombatHeld(EKeys::W);
            if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d bash heavy=%d"),BattleFrames,int(HeavyShield));
            SwordForward=FRotator(0,GetControlRotation().Yaw,0).Vector();
            ShieldGuard.lower();SwordChain={};
            Vitals->OnVitalsUpdated.Broadcast();
        }else Inventory->SetNotice(ShieldBash.cooldown>0?TEXT("Tarcza • odczekaj"):TEXT("Brak wytrzymałości"));
        return true;
    }
    if(DzCombat::Stats(W).Reach==0 && AmmoSlot(W)==INDEX_NONE){
        Inventory->SetNotice(SurvivalInventory::IsBow(W)?TEXT("Potrzebujesz gałęzi"):TEXT("Potrzebujesz kamienia"));
        return true;
    }
    if(!Attack.Begin(W,Vitals->Vitals.Stamina)) Inventory->SetNotice(TEXT("Brak wytrzymałości"));
    else{
        QueuedBowPower=-1.f;
        const FVector Input(int(CombatHeld(EKeys::W))-int(CombatHeld(EKeys::S)),int(CombatHeld(EKeys::D))-int(CombatHeld(EKeys::A)),0);
        StepAxis=FRotator(0,GetControlRotation().Yaw,0).RotateVector(Input.GetSafeNormal2D());
        AttackStep.start(W,bSprintHeld && !StepAxis.IsNearlyZero() && !bIsCrouched &&
            GetCharacterMovement()->IsMovingOnGround(),Vitals->Vitals.Stamina);
        StrikeAim=DzCombat::Stats(W).Reach>0?ReadStrikeAim():DzFoot::Aim{};
        StrikeForward=FRotator(0,GetControlRotation().Yaw,0).Vector();
        if(W==SurvivalInventory::Item::Fists)PunchSide=StrikeAim.side?-StrikeAim.side:-PunchSide;
        if(W==SurvivalInventory::Item::WoodenSword){
            SwordForward=FRotator(0,GetControlRotation().Yaw,0).Vector();
            SwordChain.start();
            SwordCut=StrikeAim.cut();
            if(BattleLive)++BattleSwings;
            if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d swing stage=%d cut=%d"),BattleFrames,SwordChain.stage,int(SwordCut));
            SwordSweep.begin(DzFinish::direction(SwordCut,SwordChain));
            WarnSentinels();
        }
        Vitals->OnVitalsUpdated.Broadcast();
    }
    return true;
}

/** A solid obstacle between the two combatants blocks both directions. */
bool ASurvivalCharacter::MonsterVisible(ASurvivalBrood* Other) const
{
    auto* Subject=Other?Other:DuelTarget.Get();
    if(!Subject)return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(DuelSight),false,this);
    Query.AddIgnoredActor(Subject);
    return !GetWorld()->LineTraceTestByChannel(GetActorLocation(),Subject->GetActorLocation(),ECC_Visibility,Query);
}

/** A shield can shear a plate without applying the nominal impact to health. */
float ASurvivalCharacter::HitGear(ASurvivalBrood* Enemy,float Damage,int32 Stress)
{
    auto& Kit=Enemy->Armour;
    const int32 MaterialIndex=SurvivalInventory::Alloy(Kit.worn);
    if(MaterialIndex<0 || Damage<=0)return Damage;
    const float Left=Kit.strike(Damage,Stress);
    const bool Broken=Kit.worn==SurvivalInventory::Item::None;
    Enemy->StrikeSound(MaterialIndex,Broken);
    if(BattleLive)BattleAudio.clash(FMath::RoundToInt((GetWorld()->GetTimeSeconds()-VoiceOrigin)*25.),DzVoice::impact(MaterialIndex,Broken));
    const FString Label=Broken?FString(TEXT("Pancerz rozbity")):USurvivalInventoryComponent::ItemName(static_cast<ESurvivalItem>(Kit.worn));
    GearMessage(FString::Printf(TEXT("%s   •   %s"),Enemy->EncounterName(),*Label));
    return Left;
}

/** Store the last three changes independently of the ordinary gold and damage notifications. */
void ASurvivalCharacter::GearMessage(const FString& Text)
{
    if(GetWorld()->GetTimeSeconds()>GearUntil)GearHistory.Reset();
    GearHistory.Add(Text);
    if(GearHistory.Num()>3)GearHistory.RemoveAt(0);
    GearUntil=GetWorld()->GetTimeSeconds()+3.8;
    if(BattleLive && FParse::Param(FCommandLine::Get(),TEXT("DZKitReview")))RefreshPreview();
    UE_LOG(LogTemp,Display,TEXT("OrcKit f=%d %s"),BattleFrames,*Text);
}

/** Keep original durability in the real backpack. Only the automated player equips immediately. */
void ASurvivalCharacter::ClaimGear(ASurvivalBrood* Enemy)
{
    if(!Enemy || Enemy->Brain.Health>0 || !Enemy->Sentinel.ironBust || !Inventory)return;
    for(auto* Source:{&Enemy->Armour.worn,&Enemy->Armour.reserve}){
        if(!SurvivalInventory::OrcGear(*Source))continue;
        const auto Type=static_cast<ESurvivalItem>(*Source);
        if(Inventory->AddItem(Type,1)!=1){
            WaitingGear.AddUnique(TWeakObjectPtr<ASurvivalBrood>(Enemy));
            Enemy->SetLifeSpan(60.f);
            GearMessage(TEXT("Pełny plecak  •  zwolnij miejsce i naciśnij E przy ciele"));
            return;
        }
        *Source=SurvivalInventory::Item::None;
        const FString Label=USurvivalInventoryComponent::ItemName(Type);
        GearMessage(FString(TEXT("Łup  +  "))+Label);
        if(BattleLive){
            for(int32 I=0;I<SurvivalInventory::Slots;++I){
                if(Inventory->GetSlot(I).Type==static_cast<SurvivalInventory::Item>(Type) && Inventory->Equip(I)){
                    GearMessage(FString(TEXT("Założono  •  "))+Label);break;
                }
            }
        }
    }
}

/** Empty weak entries never retain a corpse. Retry only in reach and line of sight. */
bool ASurvivalCharacter::RetryGear()
{
    for(int32 I=WaitingGear.Num()-1;I>=0;--I){
        auto* Enemy=WaitingGear[I].Get();
        if(!Enemy){WaitingGear.RemoveAt(I);continue;}
        if(FVector::Dist(GetActorLocation(),Enemy->PhysicalHip())>InteractionReach+75 || !MonsterVisible(Enemy))continue;
        WaitingGear.RemoveAt(I);
        ClaimGear(Enemy);return true;
    }
    return false;
}

/** Grant the reward once and clean up the local encounter. */
void ASurvivalCharacter::HitMonster(float Damage,const FVector& Impulse,bool Projectile)
{
    if(!DuelTarget.IsValid()) return;
    if(Projectile) ShotConfirmed=true;
    // Apply the chosen offensive branch once, before shield and armour mitigation.
    if(Inventory && Vitals && HasAuthority()){
        const auto Bars=Vitals->GetVitals();
        Damage=Inventory->HeroStats().StrikePower(Damage,Projectile,Bars.Health,Bars.Stamina);
    }
    if(Inventory && !Projectile){
        const auto Chest=static_cast<SurvivalInventory::Item>(Inventory->GetWorn(int32(SurvivalEquipment::Slot::Chest)));
        Damage=SurvivalInventory::PairStrike(Attack.Equipped,Chest,Damage);
    }
    auto& Brain=DuelTarget->Brain;
    auto& Defender=DuelTarget->Sentinel;
    if(Defender.rank>=0 && !Projectile && Attack.Equipped==DzCombat::Item::WoodenSword && !DuelTarget->Prone.exposed()){
        const FVector ToHero=(GetActorLocation()-DuelTarget->GetActorLocation()).GetSafeNormal2D();
        Damage=Defender.receive(Brain,Damage,float(FVector::DotProduct(ToHero,DuelTarget->GetActorForwardVector())),
            DzSentinel::sector(SwordCut,SwordSweep.sign));
        if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d defender=%d reply=%d"),BattleFrames,Defender.rank,int(Defender.result));
        if(Damage<=0)return;
    }
    if(Defender.ironBust && !DuelTarget->Prone.exposed())
        Damage=HitGear(DuelTarget.Get(),Damage,Projectile?2:DzMelee::stress(Attack.Equipped));
    const float Before=Brain.Health;
    const bool Revived=Brain.Returned,ArmourGone=Brain.Broken;
    const bool Killed=Brain.wound(Damage,Projectile);
        if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d hit rank=%d ranged=%d damage=%.0f hp=%.0f kill=%d"),BattleFrames,Defender.rank,int(Projectile),Before-Brain.Health,Brain.Health,int(Killed));
    if(!Killed && Brain.Health<Before)DuelTarget->ReactToImpact(Impulse);
    if(!Revived && Brain.Returned)Inventory->SetNotice(TEXT("Powrót zza grobu!"));
    if(!ArmourGone && Brain.Broken)Inventory->SetNotice(TEXT("Pancerz rozbity"));
    DuelFeedback.Damage(DzCombat::Feedback::Kind::Dealt,Before,!Revived && Brain.Returned?0.f:Brain.Health,GetWorld()->GetTimeSeconds());
    if(!Killed) return;
    if(Inventory) Inventory->PracticeHero(DzHero::Battle);
    if(DuelFrame>0){
        KillFrame=DuelFrame;
        FallFocus=DuelTarget->GetActorLocation()+Impulse.GetSafeNormal2D()*84.-FVector(0,0,45);
        UE_LOG(LogTemp,Display,TEXT("DuelQA lethal frame=%d"),KillFrame);
    }
    // Resolve the actual death position before releasing the focused patrol member.
    const bool Wild=WildDuel>=0 && WildDuel<DzEco::Population && Wildlife && Valley.IsValid();
    int Region=-1;
    bool RegionalFight=false;
    if(Wild){
        const auto Here=GetActorLocation()-Valley->ValleyOrigin;
        const auto There=DuelTarget->GetActorLocation()-Valley->ValleyOrigin;
        Region=DzLoot::Territory(Wildlife->dens[WildDuel/DzEco::Slots].biome,Here.X,Here.Y,There.X,There.Y);
        RegionalFight=DzHabitat::At(There.X,There.Y)>=0 || DzHabitat::At(Here.X,Here.Y)>=0;
    }
    LeaveWild(true);
    DuelTarget->Defeat(Impulse,Damage);
    // TickMissile attaches the killing shaft immediately after HitMonster returns.
    if(DuelTarget->ArrowCount() || (Projectile && SurvivalInventory::IsBow(FiredWith))){
        ArrowBodies.RemoveAll([](const TWeakObjectPtr<ASurvivalBrood>& Ref){return !Ref.IsValid() || !Ref->ArrowCount();});
        ArrowBodies.Add(DuelTarget);
        DuelTarget->SetLifeSpan(60.f);
    }
    if(RegionalFight){
        DuelTarget.Reset();RefreshPack();
        const int Prize=LocalGoods.hunt(Region,FMath::RandRange(0,99));
        FString Note=Region<0?TEXT("Poza granicą biomu"):TEXT("Brak łupu");
        if(Prize>=0)Note=FString(TEXT("+1 "))+UTF8_TO_TCHAR(DzLoot::Goods[Region][Prize]);
        if(WildGroup.count)Note+=FString::Printf(TEXT("   •   Pozostali: %d"),WildGroup.count);
        Inventory->SetNotice(Note);
        return;
    }
    ClaimGear(DuelTarget.Get());
    DuelTarget.Reset();RefreshPack();
    const int32 Gold=Inventory->AddItem(ESurvivalItem::Gold,1);
    if(WildGroup.count){
        Inventory->SetNotice(FString::Printf(TEXT("Pozostali przeciwnicy: %d   |   %s"),WildGroup.count,
            Gold?TEXT("+1 złoto"):TEXT("Plecak pełny")));
        return;
    }
    Inventory->SetNotice(Gold?TEXT("Zwycięstwo   +1 złoto"):TEXT("Zwycięstwo   Plecak pełny"));
}

ASurvivalBrood* ASurvivalCharacter::NearbyArrowBody()const{
    if(GetNetMode()!=NM_Standalone || bClimbing)return nullptr;
    ASurvivalBrood* Best=nullptr;
    double RangeSq=FMath::Square(220.);
    const auto Here=GetActorLocation();
    for(const auto& Ref:ArrowBodies){
        auto* Corpse=Ref.Get();
        if(!Corpse || !Corpse->ArrowCount())continue;
        const auto Point=Corpse->PhysicalHip()+FVector(0,0,15);
        const double DistanceSq=FVector::DistSquared(Here,Point);
        if(DistanceSq>RangeSq)continue;
        FCollisionQueryParams Ray(SCENE_QUERY_STAT(ArrowRecovery),false,this);
        Ray.AddIgnoredActor(Corpse);
        if(GetWorld()->LineTraceTestByChannel(Here,Point,ECC_Visibility,Ray))continue;
        RangeSq=DistanceSq;Best=Corpse;
    }
    return Best;
}
FString ASurvivalCharacter::RecoveryPrompt()const{
    const int32 Index=NearbyWorldPin();
    if(Index!=INDEX_NONE)return FString::Printf(TEXT("[E] Wyciągnij strzałę   •   %s"),*WorldPins[Index].Place);
    if(const auto* Corpse=NearbyArrowBody())
        return FString::Printf(TEXT("[E] Wyciągnij strzały   •   %d szt."),Corpse->ArrowCount());
    return {};
}
bool ASurvivalCharacter::RetrieveArrows(){
    const int32 Index=NearbyWorldPin();
    if(Index!=INDEX_NONE)return TakeWorldPin(Index);
    auto* Corpse=NearbyArrowBody();
    if(!Corpse)return false;
    const auto Result=Corpse->RecoverArrows(*Inventory);
    FString Summary=FString::Printf(TEXT("Strzały   •   odzyskano %d   •   złamano %d   •   zapas %d"),
        Result.saved,Result.broken,Inventory->CountItem(ESurvivalItem::Branch));
    if(Corpse->ArrowCount())Summary+=TEXT("   •   Plecak pełny");
    Inventory->SetNotice(Summary);
    return true;
}

/** Start the arrow at the eye to match the first-person reticle. */
void ASurvivalCharacter::FireMissile(int32 Slot)
{
    if(Slot==INDEX_NONE || !Inventory->RemoveItem(Slot,1)){
        Vitals->Vitals.Stamina+=DzCombat::Stats(Attack.Equipped).Cost;return;
    }
    FiredWith=Attack.Equipped;
    const bool RegionalShot=SurvivalInventory::LocalBow(FiredWith);
    if(RegionalShot)DzForge::Archery(*FlyingArrow,0,SurvivalInventory::BowRank(FiredWith),DzForge::ArchPart::Shaft);
    FlyingArrow->SetVisibility(RegionalShot);
    MissileDamage=DzCombat::Impact(Attack.Equipped,Attack.Power);
    // External camera offsets must never let a projectile start behind the player.
    const FVector Origin=WalkDemo?GetPawnViewLocation():FollowCamera->GetComponentLocation();
    MissileVelocity=(WalkDemo?GetControlRotation().Vector():FollowCamera->GetForwardVector())*DzCombat::Speed(Attack.Equipped,Attack.Power);
    MissileLife=3.f;
    Missile->SetWorldLocationAndRotation(Origin,MissileVelocity.Rotation());
    const bool BowShot=Attack.Equipped==SurvivalInventory::Item::HuntingBow;
    UStaticMesh* Arrow=BowShot?NockedArrow->GetStaticMesh():nullptr;
    Missile->SetStaticMesh(Arrow?Arrow:LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Missile->SetWorldScale3D((RegionalShot || Arrow)?FVector(1.):BowShot?FVector(.52,.018,.018):FVector(.065));
    if(FParse::Param(FCommandLine::Get(),TEXT("LesnikQA"))) UE_LOG(LogTemp,Display,TEXT("Projectile %s"),*GetNameSafe(Missile->GetStaticMesh()));
    Missile->SetVisibility(!RegionalShot);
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
        const bool Block=GetWorld()->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(2.f),Query);
        const bool Shaft=SurvivalInventory::IsBow(FiredWith);
        FVector Bark;
        if(Shaft && Valley.IsValid() && Valley->TraceTrunk(A,Block?FVector(Hit.Location):B,Bark)){
            MissileLife=0;
            PinToWorld(Valley->GetRootComponent(),Bark,TEXT("Pień"));
        }else if(Block){
            MissileLife=0;
            if((DuelTarget.IsValid() && Hit.GetActor()==DuelTarget.Get()) || FocusWild(Hit.GetActor())){
                auto* Victim=DuelTarget.Get();
                if(Victim){
                    const float PriorHP=Victim->Brain.Health;
                    const bool ArrowHit=SurvivalInventory::IsBow(FiredWith);
                    const auto Shot=ArrowHit?Victim->LocateArrow(Hit.ImpactPoint,MissileVelocity):ASurvivalBrood::FShotSurface{};
                    HitMonster(DzWound::impact(MissileDamage,Shot.Zone),MissileVelocity,true);
                    if(ArrowHit && IsValid(Victim) && Victim->Brain.Health<PriorHP){
                        const bool Survived=Victim->Brain.Health>0;
                        if(Survived)Victim->Wounds.apply(Shot.Zone);
                        Victim->EmbedArrow(Shot,FiredWith);
                        if(Shot.Zone==DzWound::Zone::Head)GearMessage(TEXT("Trafienie w głowę   +75% obrażeń"));
                        else if(Survived && Shot.Zone==DzWound::Zone::Arm)GearMessage(TEXT("Ranna ręka   −25% obrażeń przez 5 s"));
                        else if(Survived && Shot.Zone!=DzWound::Zone::Body)GearMessage(TEXT("Ranna noga   −40% prędkości przez 6 s"));
                    }
                }
            }
            else if(Shaft && Hit.GetComponent() && !Hit.bStartPenetrating && !Cast<APawn>(Hit.GetActor())){
                const auto* Node=Cast<ASurvivalHarvestActor>(Hit.GetActor());
                const TCHAR* Place=Node?(Node->bRock?TEXT("Skała"):TEXT("Drzewo")):
                    Hit.ImpactNormal.Z>.7?TEXT("Podłoże"):TEXT("Przeszkoda");
                PinToWorld(Hit.GetComponent(),Hit.ImpactPoint,Place);
            }else Inventory->SetNotice(TEXT("Pocisk trafił w przeszkodę"));
        }else Missile->SetWorldLocationAndRotation(B,MissileVelocity.Rotation());
    }
    if(MissileLife<=0){Missile->SetVisibility(false);FlyingArrow->SetVisibility(false);}
}

/** Lock facing during the tell so stepping aside can evade the bite. */
void ASurvivalCharacter::TickMonster(float Dt,ASurvivalBrood* Enemy,bool Allowed,float Wing)
{
    const int32 Venom=Enemy->Brain.pulse(Dt);
    const bool Human=Enemy->Sentinel.rank>=0;
    auto& Assault=Enemy->Sentinel.assault;
    if(Enemy->Sentinel.ironBust && Enemy->Armour.change(Dt,Enemy->Brain.Health>0 &&
       !Enemy->Brain.Telegraph && !Enemy->Brain.Stunned && Enemy->Prone.remaining<=0)){
        GearMessage(FString::Printf(TEXT("%s   •   zapasowy kirys 1/3"),Enemy->EncounterName()));
    }
    const bool Warning=Enemy->Brain.Telegraph;
    if(Human)Assault.tick(Dt,Warning,Enemy->Brain.Delay);
    if(Venom>0){
        const float OldHealth=Vitals->GetVitals().Health;
        Vitals->ApplySurvivalDamage(Venom);
        DuelFeedback.Damage(DzCombat::Feedback::Kind::Taken,OldHealth,Vitals->GetVitals().Health,GetWorld()->GetTimeSeconds());
        if(Vitals->GetVitals().Health<=0)return;
    }
    if(Enemy->Prone.remaining>0){
        if(Human && Enemy->GroundGuard.age>=0)
            TickGroundKick(Enemy,this,Dt,Enemy->GroundGuard.age>=.07f,Enemy->Sentinel.energy);
        Enemy->Brain.Delay=FMath::Max(0.f,Enemy->Brain.Delay-Dt);
        return;
    }
    const FVector Gap=GetActorLocation()-Enemy->GetActorLocation();
    const FVector Dir=Gap.GetSafeNormal2D();
    if(!Enemy->Brain.Telegraph) Enemy->SetActorRotation(Dir.Rotation());
    const float Dot=Enemy->Brain.strikeFacing(float(FVector::DotProduct(Dir,Enemy->GetActorForwardVector())),
        float(FVector::DotProduct(Dir,Enemy->GetActorRightVector())));
    const bool Clear=MonsterVisible(Enemy);
    if(Human && Enemy->Sentinel.hold>0 && !Enemy->Brain.Telegraph){
        Enemy->Brain.decide(Dt,float(Gap.Size()),Dot,false);
        Enemy->GetCharacterMovement()->StopMovementImmediately();
        Enemy->PoseLegs(Dt);return;
    }
    if(Enemy==PushedEnemy.Get() && Enemy->Brain.Stunned && Enemy->Brain.Delay>0){
        Enemy->Brain.decide(Dt,float(Gap.Size()),Dot,false);
        Enemy->PoseLegs(Dt);return;
    }
    if(!Allowed && !Enemy->Brain.Telegraph){
        auto* Movement=Enemy->GetCharacterMovement();
        Enemy->Brain.decide(Dt,float(Gap.Size()),Dot,false);
        if(Movement->IsMovingOnGround()){
            const float Radius=Human?178.f:Enemy->Brain.profile().Start+70.f;
            const float Forward=FMath::Clamp((float(Gap.Size2D())-Radius)/115.f,-1.f,1.f);
            const float Side=Gap.Size2D()<650.?Wing*.56f:Wing*.19f;
            const FVector Offset=Dir*Forward+FVector(-Dir.Y,Dir.X,0)*Side;
            Movement->MaxWalkSpeed=Enemy->Wounds.pace()*Enemy->Brain.speed(float(Gap.Size()))*.82f;
            if(Offset.SizeSquared()>.025)Enemy->AddMovementInput(Offset.GetSafeNormal2D(),1.f,true);
            else Movement->StopMovementImmediately();
        }
        Enemy->PoseLegs(Dt);
        return;
    }
    const float Facing=FVector::DotProduct(-Dir,GetControlRotation().Vector().GetSafeNormal2D());
    if(!Human && Enemy->ReadGuard(Dt,float(Gap.Size()),Clear,ShieldGuard.held,Facing)){
        Enemy->PoseLegs(Dt);
        return;
    }
    const bool Travelling=!Human && Enemy->TryCreatureMove(Gap,Clear);
    const auto Move=Enemy->Brain.decide(Dt,Gap.Size(),Dot,Clear && (!Travelling || Enemy->Brain.Telegraph));
    if(Human && !Warning && Enemy->Brain.Telegraph)Enemy->Sentinel.recovery.announce(Assault,float(Gap.Size()),Enemy->Sentinel.energy);
    Enemy->PoseLegs(Dt);
    if(Travelling && Move!=DzCombat::Intent::Bite)return;
    const auto Form=Enemy->Brain.Form;
    const auto Profile=Enemy->Brain.profile();
    Enemy->GetCharacterMovement()->MaxWalkSpeed=Enemy->Wounds.pace()*Enemy->Brain.speed(float(Gap.Size()));
    if(Move==DzCombat::Intent::Chase){
        // Standalone replay only. Keep real movement, acceleration and contact checks.
        if(Training && DuelFrame>0 && DuelFrame<152 && GetNetMode()==NM_Standalone &&
            FParse::Param(FCommandLine::Get(),TEXT("DZBeastFilm")))
            Enemy->GetCharacterMovement()->MaxWalkSpeed=Form==DzCombat::Species::Spider?78.f:104.f;
        const FVector Approach=Dir+FVector(-Dir.Y,Dir.X,0)*Enemy->Brain.flank(float(Gap.Size()));
        Enemy->AddMovementInput(Approach.GetSafeNormal2D(),1.f,true);
        return;
    }
    if(Move==DzCombat::Intent::Rest && Enemy->Brain.retreat()){
        Enemy->AddMovementInput(-Dir,.86f,true);
        return;
    }
    if(!Travelling)Enemy->GetCharacterMovement()->StopMovementImmediately();
    if(Move!=DzCombat::Intent::Bite) return;
    if(Evasion.avoids()){
        if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d evade roll=%d"),BattleFrames,int(Evasion.roll));
        Inventory->SetNotice(Evasion.roll?TEXT("Przewrót • uniknięto ciosu"):TEXT("Unik • bez obrażeń"));
        return;
    }
    if(Human && Assault.shield && Gap.Size()>150.)return;
    const float BeforeGuard=Vitals->Vitals.Stamina;
    const bool UsingShield=ShieldGuard.held;
    const int32 RawLoss=BladeGuard.held?
        BladeGuard.defend(IncomingSector(Enemy),Profile,Vitals->Vitals.Stamina):
        ShieldGuard.defend(Facing,Profile,Vitals->Vitals.Stamina);
    if(ShieldGuard.broken>0)Inventory->SetNotice(TEXT("Garda przełamana • za mało energii"));
    if(UsingShield && Training && FParse::Param(FCommandLine::Get(),TEXT("DuelQA"))){
        UE_LOG(LogTemp,Display,TEXT("ShieldQA blocked=%d raw=%d taken=%d cost=%.0f facing=%.2f"),
            int(RawLoss<Profile.Damage),Profile.Damage,RawLoss,BeforeGuard-Vitals->Vitals.Stamina,Facing);
    }
    const int32 Loss=Enemy->Wounds.outgoing(RawLoss);
    Enemy->Brain.recordDefense(RawLoss);
        if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d defence blade=%d shield=%d loss=%d"),BattleFrames,int(BladeGuard.held),int(ShieldGuard.held),Loss);
    Enemy->GuardRead.observe(RawLoss,Profile);
    if(RawLoss<Profile.Damage) BlockConfirmed=true;
    const float Shove=Enemy->Brain.contact(RawLoss,Vitals->Vitals.Stamina);
    if(Shove>0)LaunchCharacter(Dir*Shove+FVector(0,0,125),true,true);
    if(Enemy->Brain.Id<4 && Form==DzCombat::Species::Wraith && RawLoss==Profile.Damage) Inventory->SetNotice(TEXT("Widmo wysysa wytrzymałość"));
    const double Now=GetWorld()->GetTimeSeconds();
    DuelFeedback.Defense(RawLoss,Now,Profile.Damage);
    const float Before=Vitals->GetVitals().Health;
    if(Human && Assault.connects(float(Gap.Size()),Clear,RawLoss==Profile.Damage) && FallFromShield(Enemy))return;
    if(Loss>0){
        const int32 ChestSlot=int32(SurvivalEquipment::Slot::Chest);
        const auto Old=Inventory->GetWorn(ChestSlot);
        const int32 NetLoss=Inventory->AbsorbOrcHit(Loss);
        Vitals->ApplySurvivalDamage(NetLoss);
        if(Inventory->GetWorn(ChestSlot)!=Old)
            GearMessage(FString::Printf(TEXT("Twój pancerz   •   −%d obrażeń   •   %d/3"),Loss-NetLoss,
                SurvivalInventory::Plates(static_cast<SurvivalInventory::Item>(Inventory->GetWorn(ChestSlot)))));
    }
    else {Enemy->Brain.Delay=2.2f;Vitals->OnVitalsUpdated.Broadcast();}
    DuelFeedback.Damage(DzCombat::Feedback::Kind::Taken,Before,Vitals->GetVitals().Health,Now);
    if(Loss==0) Inventory->SetNotice(TEXT("Parada! Kontratak"));
}

/** Update all members while preserving one full warning and recovery sequence at a time. */
void ASurvivalCharacter::TickPack(float Dt)
{
    if(!WildGroup.count){TickMonster(Dt,DuelTarget.Get());return;}
    auto Candidates=PackView();
    // Prefer a recovered guard only when no other attack has been committed.
    if(WildGroup.active<0){
        for(int32 S=0;S<DzEco::Slots;++S){
            const int32 I=WildGroup.ids[S];
            if(I<0 || !Candidates[S].ready || !Candidates[S].clear || Candidates[S].distance>390)continue;
            auto* Guard=WildActors[I].Get();
            if(!Guard || Guard->Sentinel.recovery.window<=0)continue;
            for(int32 J=0;J<DzEco::Slots;++J)if(J!=S)Candidates[J].ready=false;
            break;
        }
    }
    const int32 Turn=WildGroup.choose(Candidates,Dt);
    bool Committed=false,Chasing=false;
    for(int32 S=0;S<DzEco::Slots && Vitals->GetVitals().Health>0;S++){
        const int32 I=WildGroup.ids[S];if(I<0)continue;
        auto* Actor=WildActors[I].Get();if(!Actor)continue;
        TickMonster(Dt,Actor,WildGroup.count==1 || Turn==S,WildGroup.wing(S));
        if(PlayerFall.active)break;
        if(Turn==S){
            Committed=Actor->Brain.Telegraph || Actor->GuardRead.phase!=DzGuard::Phase::Ready;
            Chasing=Actor->Brain.Delay<=0 && !Actor->Brain.Stunned;
        }
    }
    WildGroup.finish(Committed,Chasing);
}

/** Probe the whole active party before applying damage. A kill may transfer focus mid-frame. */
void ASurvivalCharacter::SweepSword(bool ShieldContact)
{
    static_assert(DzSword::Capacity==DzEco::Slots);
    const bool Pack=WildGroup.count>0;
    const FVector Right(-SwordForward.Y,SwordForward.X,0);
    const FVector Origin=GetActorLocation();
    const auto Saved=DuelTarget;
    TWeakObjectPtr<ASurvivalBrood> Bodies[DzSword::Capacity];
    DzSword::Targets Targets{};
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SwordSweepSight),false,this);
    for(int32 I=0;I<DzSword::Capacity;I++){
        if(Pack && WildGroup.ids[I]>=0)Bodies[I]=WildActors[WildGroup.ids[I]];
        if(!Pack && I==0)Bodies[I]=Saved;
        if(Bodies[I].IsValid())Query.AddIgnoredActor(Bodies[I].Get());
    }
    for(int32 I=0;I<DzSword::Capacity;I++){
        auto* Enemy=Bodies[I].Get();
        if(!Enemy || Enemy->Brain.Health<=0 || (!ShieldContact && (SwordSweep.mask&(1u<<I))))continue;
        const FVector Point=!ShieldContact && SwordCut==DzFinish::Cut::Down?
            Enemy->StrikePoint():Enemy->GetActorLocation();
        const FVector Delta=Point-Origin;
        auto& P=Targets[I];
        P={float(FVector::DotProduct(Delta,SwordForward)),float(FVector::DotProduct(Delta,Right)),float(Delta.Z),true};
        if(DzSword::eligible(P) && (ShieldContact || DzFoot::inArc(StrikeAim,P.forward,P.right)))
            P.visible=!GetWorld()->LineTraceTestByChannel(Origin,Point,ECC_Visibility,Query);
    }
    if(ShieldContact){
        const int32 Slot=ShieldBash.pick(Targets);
        if(Slot>=0)PushWithShield(Bodies[Slot].Get());
        else Inventory->SetNotice(TEXT("Tarcza • pudło"));
        return;
    }
    if(DzFinish::vertical(SwordCut)){
        if(Attack.Mode!=DzCombat::Phase::Recover)return;
        SwordSweep.open=false;
        const int32 Slot=DzFinish::nearest(Targets);
        if(Slot>=0)StrikeVertical(Bodies[Slot].Get(),Targets[Slot]);
        else Inventory->SetNotice(TEXT("Pudło"));
        if(Pack && Saved.IsValid())FocusWild(Saved.Get());
        return;
    }
    const auto Hits=SwordSweep.step(Attack,Targets);
    for(int32 K=0;K<Hits.count;K++){
        const auto Contact=Hits.list[K];
        auto* Enemy=Bodies[Contact.slot].Get();
        if(!Enemy || Enemy->Brain.Health<=0 || (Pack && !FocusWild(Enemy)))continue;
        const FVector Radial=SwordForward*FMath::Cos(Contact.angle)+Right*FMath::Sin(Contact.angle);
        const FVector Tangent=SwordForward*FMath::Sin(Contact.angle)-Right*FMath::Cos(Contact.angle);
        HitMonster(SwordChain.damage(Enemy->Brain.swordDamage()),Radial*.37+Tangent*(.93*SwordSweep.sign)+FVector::UpVector*(StrikeAim.up*.48));
    }
    if(Pack && Saved.IsValid())FocusWild(Saved.Get());
    if(!SwordSweep.open && !SwordSweep.mask)Inventory->SetNotice(TEXT("Pudło"));
}

/** Aimed finishers reuse normal damage, revival and reward bookkeeping. */
void ASurvivalCharacter::StrikeVertical(ASurvivalBrood* Enemy,const DzSword::Target& Target)
{
    if(!Enemy || (WildGroup.count && !FocusWild(Enemy)))return;
    const bool Finish=Enemy->Prone.finish(SwordCut,Target);
    if(Finish && Enemy->Sentinel.rank>=0 && Enemy->GroundGuard.lift>=.95f){
        const float Facing=FVector::DotProduct(Enemy->GetActorForwardVector(),
            (GetActorLocation()-Enemy->GetActorLocation()).GetSafeNormal2D());
        const bool Trapped=!Enemy->SelectRoll(*Enemy,false);
        if(Enemy->GroundGuard.block(true,Trapped,Facing,Enemy->Sentinel.energy)){
            Enemy->Prone.remaining=FMath::Max(Enemy->Prone.remaining,1.05f);
            Inventory->SetNotice(TEXT("Strażnik zablokował dobicie"));return;
        }
    }
    const float Damage=Finish?Enemy->Brain.Health*2.f:SwordChain.damage(Enemy->Brain.swordDamage());
        if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d vertical finish=%d"),BattleFrames,int(Finish));
    HitMonster(Damage,SwordForward+FVector(0,0,SwordCut==DzFinish::Cut::Down?-.8:.8));
}

/** Break the tell without granting a parry bonus or dealing sword damage. */
void ASurvivalCharacter::PushWithShield(ASurvivalBrood* Enemy)
{
    if(!Enemy || Enemy->Prone.remaining>0)return;
    if(Enemy->Sentinel.ironBust)HitGear(Enemy,1,HeavyShield?2:1);
    PushedEnemy=Enemy;
    PushDirection=(Enemy->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
    Enemy->GuardRead.cancel();
    auto& Brain=Enemy->Brain;
    Brain.Telegraph=false;Brain.Combo=false;Brain.Stunned=true;
    Brain.Delay=FMath::Max(Brain.Delay,1.28f);
    Enemy->GetCharacterMovement()->StopMovementImmediately();
    if(HeavyShield && Enemy->Sentinel.rank>=0)
        Enemy->SetActorRotation((-PushDirection).Rotation());
    if(Enemy->KnockDown(HeavyShield,GetDistanceTo(Enemy),PushDirection)){
        if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d knockdown=%d"),BattleFrames,Enemy->Sentinel.rank);
        Inventory->SetNotice(TEXT("Powalenie • przygotuj cięcie w dół"));return;
    }
    Enemy->Sentinel.cancel();
    Enemy->ReactToImpact(PushDirection);
    ShieldBash.pushTime=.32f;
    Inventory->SetNotice(TEXT("Tarcza • odepchnięcie"));
}

/** Resolve one hit and sweep the enemy capsule without crossing walls. */
void ASurvivalCharacter::TickShieldBash(float Dt)
{
    if(!bShieldShown)ShieldBash.active=false;
    const float Distance=ShieldBash.push(Dt);
    auto* Enemy=PushedEnemy.Get();
    if(Distance>0 && Enemy && Enemy->Brain.Health>0){
        FHitResult Hit;
        Enemy->AddActorWorldOffset(PushDirection*Distance,true,&Hit);
        if(Hit.bBlockingHit)ShieldBash.pushTime=0;
    }
    if(Enemy && !Enemy->Brain.Stunned && ShieldBash.pushTime<=0)PushedEnemy.Reset();
    if(ShieldBash.tick(Dt))SweepSword(true);
}

/** Sample movement once so camera turns cannot steer an ongoing roll. */
void ASurvivalCharacter::StartEvasion(bool Roll)
{
    if(ShieldBash.active || Evasion.cooldown>0 || !DzFoot::canBreak(Attack) || StrokeState.Pending ||
       bStartingStyle || bInventoryOpen || bBuildMode || bClimbing || RidingDemo ||
       !GetCharacterMovement()->IsMovingOnGround())return;
    if(!Evasion.begin(Roll,Vitals->Vitals.Stamina)){
        Inventory->SetNotice(TEXT("Brak wytrzymałości"));return;
    }
    Attack={};SwordSweep.open=false;BladeGuard={};
    FVector Axis(int(CombatHeld(EKeys::W))-int(CombatHeld(EKeys::S)),int(CombatHeld(EKeys::D))-int(CombatHeld(EKeys::A)),0);
    if(Axis.IsNearlyZero())Axis=FVector(GetInputAxisValue(TEXT("MoveForward")),GetInputAxisValue(TEXT("MoveRight")),0);
    if(Axis.SizeSquared()<.01)Axis=FVector(-1,0,0);
    if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d evasion roll=%d"),BattleFrames,int(Roll));
    SwordChain={};
    if(BattleLive && CombatHeld(EKeys::A))Axis=FVector(0,-1,0);
    EvadeDirection=FRotator(0,GetControlRotation().Yaw,0).RotateVector(Axis.GetSafeNormal2D());
    ShieldGuard.lower();HeldNode.Reset();
    GetCharacterMovement()->StopMovementImmediately();
    ConsumeMovementInputVector();
    Vitals->OnVitalsUpdated.Broadcast();
}

/** Stop at blocking geometry without teleporting or turning off gravity. */
void ASurvivalCharacter::TickEvasion(float Dt)
{
    if(Evasion.remaining>0 && (!GetCharacterMovement()->IsMovingOnGround() || RidingDemo || bClimbing))
        Evasion.remaining=0;
    const float Distance=Evasion.advance(Dt);
    if(Distance<=0)return;
    FHitResult Hit;
    AddActorWorldOffset(EvadeDirection*Distance,true,&Hit);
    if(Hit.bBlockingHit)Evasion.remaining=0;
}

/** Spawn the scarlet player body and select a clear side view for the fall. */
bool ASurvivalCharacter::FallFromShield(ASurvivalBrood* Enemy)
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC || PlayerFall.active || !GetCharacterMovement()->IsMovingOnGround())return false;
    const FVector Origin=GetActorLocation();
    const FVector Forward=(Enemy->GetActorLocation()-Origin).GetSafeNormal2D();
    FActorSpawnParameters Params;
    Params.Owner=this;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector Site=Origin+FVector(0,0,92.-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    auto* Body=GetWorld()->SpawnActor<ASurvivalBrood>(ASurvivalBrood::StaticClass(),Site,Forward.Rotation(),Params);
    if(!Body)return false;
    Body->SetActorEnableCollision(false);
    Body->GetCharacterMovement()->DisableMovement();
    if(!Body->ConfigureSentinel(3) || !Body->KnockDown(true,0.f,-Forward)){
        Body->Destroy();return false;
    }
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Forward);
    FVector Eye=Origin+Side*290.+FVector(0,0,300);
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PlayerFallCamera),false,this);
    for(int32 I:WildGroup.ids)if(I>=0 && WildActors[I].IsValid())Query.AddIgnoredActor(WildActors[I].Get());
    if(GetWorld()->LineTraceSingleByChannel(Hit,Origin,Eye,ECC_Camera,Query))Eye=Hit.Location+Hit.Normal*12.;
    auto* Camera=GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(),Eye,(Origin-Eye).Rotation(),Params);
    if(!Camera){Body->Destroy();return false;}
    FallCamera=Camera;FallenPlayer=Body;Executioner=Enemy;PlayerFall.begin();
        if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d playerDown=%d"),BattleFrames,Enemy->Sentinel.rank);
    Attack={};SwordSweep.open=false;SwordChain={};ShieldGuard.lower();BladeGuard={};
    HeldNode.Reset();StopJumping();ConsumeMovementInputVector();
    GetCharacterMovement()->DisableMovement();Vitals->SetWantsSprint(false);
    SetActorHiddenInGame(true);PC->SetViewTarget(Camera);
    Inventory->SetNotice(TEXT("Powalenie • przygotuj X"));
    return true;
}

/** Obstacles and distance to the moving pelvis can invalidate a committed thrust. */
DzSword::Target ASurvivalCharacter::ExecutionTarget(ASurvivalBrood* Enemy)const
{
    if(!Enemy || !FallenPlayer.IsValid())return {};
    const FVector Point=FallenPlayer->PhysicalHip();
    const FVector Delta=Enemy->GetActorRotation().UnrotateVector(Point-Enemy->GetActorLocation());
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ExecutionSight),false,Enemy);
    Query.AddIgnoredActor(this);
    const bool Clear=!GetWorld()->LineTraceTestByChannel(Enemy->GetActorLocation(),Point,ECC_Visibility,Query);
    return {float(Delta.X),float(Delta.Y),float(Delta.Z),Clear};
}

/** Test the capsule corridor and require support along the retreat. */
bool ASurvivalCharacter::SelectFallRoll(bool PreferRight)
{
    if(!FallenPlayer.IsValid())return false;
    return FallenPlayer->SelectRoll(*this,PreferRight);
}

/** A paid kick can miss if the attacker retreats or steps behind cover. */
void ASurvivalCharacter::TickGroundKick(ASurvivalBrood* Body,ACharacter* Attacker,float Dt,bool Press,float& Energy)
{
    if(!Attacker || Body->GroundGuard.age<0)return;
    const FVector Gap=Attacker->GetActorLocation()-Body->GetActorLocation();
    const FVector Dir=Gap.GetSafeNormal2D();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(GroundKick),false,Body);
    Query.AddIgnoredActor(Attacker);Query.AddIgnoredActor(this);
    const bool Clear=!GetWorld()->LineTraceTestByChannel(Body->PhysicalHip(),Attacker->GetActorLocation(),ECC_Visibility,Query);
    const float Before=Energy;
    const bool Hit=Body->GroundGuard.advance(Dt,Press,Energy,float(Gap.Size()),
        float(FVector::DotProduct(Body->GetActorForwardVector(),Dir)),Clear);
    if(Energy<Before && Attacker!=this)Vitals->OnVitalsUpdated.Broadcast();
    if(!Hit)return;
    Attacker->LaunchCharacter(Dir*520.+FVector(0,0,155),true,true);
        if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d kick=%d"),BattleFrames,Body->Sentinel.rank);
    if(Attacker!=this && Executioner.IsValid()){
        Executioner->Brain.Stunned=true;Executioner->Brain.Delay=1.35f;
        Executioner->Sentinel.recoil=.7f;
    }
    Inventory->SetNotice(Attacker==this?TEXT("Strażnik odpycha kopnięciem"):TEXT("Kopnięcie • odepchnięcie"));
}

/** Only the guard who landed the shield attack may attempt the finish. */
void ASurvivalCharacter::TickPlayerFall(float Dt)
{
    auto* PC=Cast<APlayerController>(Controller);
    auto* Enemy=Executioner.Get();
    if(DefeatView>0){
        if(Enemy){
            auto& Swing=Enemy->Sentinel.assault.execution;
            Swing=FMath::Max(0.f,Swing-2.7f*Dt);
            Enemy->PoseLegs(Dt);
        }
        DefeatView=FMath::Max(0.f,DefeatView-Dt);
        if(DefeatView<=0)EndPlayerFall();
        return;
    }
    if(!PC || !Vitals || !FallenPlayer.IsValid() || Vitals->GetVitals().Health<=0){
        EndPlayerFall();return;
    }
    const bool Ready=Enemy && Enemy->Brain.Health>0 && !Enemy->Brain.Stunned && Enemy->Prone.remaining<=0;
    const auto Target=ExecutionTarget(Enemy);
    const bool Requested=CombatPressed(EKeys::X) && !PlayerFall.escaped;
    const bool RouteOpen=Requested && SelectFallRoll(GetInputAxisValue(TEXT("MoveRight"))>0.f);
    if(Requested && !RouteOpen && PlayerFall.canRise())
        Inventory->SetNotice(TEXT("Brak miejsca na przewrót"));
    auto* Fallen=FallenPlayer.Get();
    auto& Shield=Fallen->GroundGuard;
    const bool Held=CombatHeld(EKeys::RightMouseButton);
    const bool Trapped=!PlayerFall.escaped && !PlayerFall.resolved && bShieldShown && Held &&
        PlayerFall.age>=.55f && !SelectFallRoll(false);
    Shield.prepare(Dt,Trapped,bShieldShown,Held,Vitals->Vitals.Stamina);
    const float Facing=Enemy?float(FVector::DotProduct(Fallen->GetActorForwardVector(),
        (Enemy->GetActorLocation()-Fallen->GetActorLocation()).GetSafeNormal2D())):0;
    const auto Result=PlayerFall.tick(Dt,RouteOpen,
        Vitals->Vitals.Stamina,Ready,Target,Trapped?&Shield:nullptr,Facing);
    if(Shield.age==0){Vitals->OnVitalsUpdated.Broadcast();Inventory->SetNotice(TEXT("Blok • LPM kopnięcie"));}
    TickGroundKick(Fallen,Enemy,Dt,CombatPressed(EKeys::LeftMouseButton),Vitals->Vitals.Stamina);
    if(PlayerFall.escaped && Result!=DzPlayerFall::Event::Lethal){
        auto* Body=FallenPlayer.Get();
        const FVector Back=Body->RollAxis();
        const float Travel=PlayerFall.retreat();
        AddActorWorldOffset(Back*(Travel-Body->RollTravel),true);
        Body->RollTravel=float(FVector::DotProduct(GetActorLocation()-Body->GetActorLocation(),Back));
        Body->RollPhase=FMath::Min(1.f,PlayerFall.rollTime/DzPlayerFall::RollDuration);
        Body->Prone.remaining=1.f;
    }
    for(int32 I:WildGroup.ids)if(I>=0){
        auto* Guard=WildActors[I].Get();if(!Guard)continue;
        const bool Closing=!PlayerFall.escaped && Guard==Enemy && Ready && Target.visible && Target.forward>145 && PlayerFall.age<1.f;
        if(!Closing && !(Guard==Enemy && Shield.spent))Guard->GetCharacterMovement()->StopMovementImmediately();
        auto& Assault=Guard->Sentinel.assault;
        Assault.tick(Dt,false,0);
        Assault.execution=Guard==Enemy && Ready?PlayerFall.stroke():0;
        if(Closing)
            Guard->AddMovementInput(Guard->GetActorForwardVector(),.42f,true);
        Guard->PoseLegs(Dt);
    }
    using Event=DzPlayerFall::Event;
    if(Result==Event::Rise){
        if(BattleLive)UE_LOG(LogTemp,Display,TEXT("ValleyLive f=%d escape=%d"),BattleFrames,int(FallenPlayer->RollRoute));
        Vitals->OnVitalsUpdated.Broadcast();
        const auto Route=FallenPlayer->RollRoute;
        Inventory->SetNotice(Route==DzPlayerFall::Route::Left?TEXT("Przewrót w lewo"):
            Route==DzPlayerFall::Route::Right?TEXT("Przewrót w prawo"):TEXT("Przewrót w tył"));
    }else if(Result==Event::Lethal){
        Enemy->Sentinel.assault.execution=1;Enemy->PoseLegs(.04f);
        FallenPlayer->Defeat(Enemy->GetActorForwardVector()-FVector(0,0,.8),100);
        DefeatView=1.1f;
        Vitals->ApplySurvivalDamage(Vitals->GetVitals().Health);
    }else if(Result==Event::Standing){
        if(PlayerFall.escaped && Ready){
            PC->SetControlRotation((Enemy->GetActorLocation()-GetActorLocation()).GetSafeNormal2D().Rotation());
            Enemy->Brain.recordDefense(0);
            Enemy->Brain.Delay=FMath::Max(.65f,Enemy->Brain.Delay);
            Enemy->Sentinel.cancel();Enemy->Sentinel.recoil=.55f;
            Inventory->SetNotice(TEXT("Kontra • W + LPM"));
        }
        EndPlayerFall();
    }
}

/** Release transient actors on recovery, defeat or map exit. */
void ASurvivalCharacter::EndPlayerFall()
{
    if(!PlayerFall.active && !FallCamera.IsValid() && !FallenPlayer.IsValid())return;
    if(auto* Enemy=Executioner.Get())Enemy->Sentinel.assault.execution=0;
    if(auto* PC=Cast<APlayerController>(Controller))PC->SetViewTarget(this);
    if(FallCamera.IsValid())FallCamera->Destroy();
    if(FallenPlayer.IsValid())FallenPlayer->Destroy();
    FallenPlayer.Reset();FallCamera.Reset();Executioner.Reset();PlayerFall={};DefeatView=0;
    SetActorHiddenInGame(false);ConsumeMovementInputVector();
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

/** Drive a single encounter, with no global actor search or per-frame spawning. */
void ASurvivalCharacter::TickDuel(float Dt)
{
    if(!WorldPins.IsEmpty())PruneWorldPins();
    if(PlayerFall.active || DefeatView>0){TickPlayerFall(Dt);return;}
    if(!DuelTarget.IsValid()){DodgeTaps={};Evasion={};SwordChain={};ShieldBash={};BladeGuard={};PushedEnemy.Reset();}
    // Finish a lethal slash instead of snapping to idle as soon as the target dies.
    if(!DuelTarget.IsValid() && Attack.Mode==DzCombat::Phase::Recover &&
       Attack.Equipped==SurvivalInventory::Item::WoodenSword && CombatWeapon()==Attack.Equipped){
        Attack.Step(Dt,Attack.Equipped,false,false,Vitals->Vitals.Stamina);
        return;
    }
    if(!DuelTarget.IsValid() && MissileLife<=0 && Attack.Mode==DzCombat::Phase::Idle){
        TickDefense(Dt);return;
    }
    if(!DuelTarget.IsValid() && Vitals && Vitals->GetVitals().Health>0 &&
       (SurvivalInventory::IsBow(Attack.Equipped) || (MissileLife>0 && SurvivalInventory::IsBow(FiredWith)))){
        if(MissileLife>0)TickMissile(Dt);
        StepWeapon(Dt,CombatWeapon());
        return;
    }
    if(!DuelTarget.IsValid() || !Vitals || Vitals->GetVitals().Health<=0 ||
       GetDistanceTo(DuelTarget.Get())>4500.f){
        LeaveWild(false);
        if(DuelTarget.IsValid()) DuelTarget->Destroy();
        DuelTarget.Reset();Evasion={};BladeGuard={};ShieldGuard.lower();Attack={};MissileLife=0;Missile->SetVisibility(false);FlyingArrow->SetVisibility(false);return;
    }
    auto* Player=Cast<APlayerController>(Controller);
    if(!Player) return;
    const auto W=CombatWeapon();
    if(W==DzCombat::Item::WoodenSword)SwordChain.tick(Dt);
    else SwordChain={};
    TickShieldBash(Dt);
    const bool Free=!MenuVisible && !Atlas && !bJournalOpen && !bTownPanel && !HeroSheetOpen && !bInventoryOpen && !bBuildMode;
    if(Free){
        const unsigned Edges=unsigned(CombatPressed(EKeys::W)) | unsigned(CombatPressed(EKeys::S))<<1 |
            unsigned(CombatPressed(EKeys::A))<<2 | unsigned(CombatPressed(EKeys::D))<<3;
        const bool Quick=!BattleLive && DodgeTaps.update(Dt,Edges);
        if(CombatPressed(EKeys::X))StartEvasion(true);
        else if(Quick || CombatPressed(EKeys::LeftAlt))StartEvasion(false);
    }else DodgeTaps={};
    TickEvasion(Dt);
    TickDefense(Dt);
    if(MissileLife>0) TickMissile(Dt);
    if(!DuelTarget.IsValid()) return;
    StepWeapon(Dt,W);
    if(DuelTarget.IsValid()) TickPack(Dt);
}
void ASurvivalCharacter::StepWeapon(float Dt,SurvivalInventory::Item W){
    const int32 Ammo=Attack.Mode==DzCombat::Phase::Draw && MissileLife<=0?AmmoSlot(W):INDEX_NONE;
    if(AttackStep.active){
        if(!DuelTarget.IsValid() || W!=Attack.Equipped || !GetCharacterMovement()->IsMovingOnGround() ||
           Attack.Mode!=DzCombat::Phase::Windup)AttackStep.active=false;
        const double Advance=AttackStep.travel(Attack,Dt);
        if(Advance>0){
            FHitResult Block;
            AddActorWorldOffset(StepAxis*Advance,true,&Block);
            if(Block.bBlockingHit)AttackStep.active=false;
        }
    }
    const auto Result=DzNock::advance(Attack,QueuedBowPower,Dt,W,CombatHeld(EKeys::LeftMouseButton),Ammo!=INDEX_NONE,Vitals->Vitals.Stamina);
    if(Result==DzCombat::Event::Fire){FireMissile(Ammo);Vitals->OnVitalsUpdated.Broadcast();}
    if(!DuelTarget.IsValid())return;
    if(W!=SurvivalInventory::Item::WoodenSword || Attack.Mode==DzCombat::Phase::Idle)SwordSweep.open=false;
    for(int32 I:WildGroup.ids)if(I>=DzEco::Population){
        if(auto* Enemy=WildActors[I].Get())
            Enemy->Sentinel.tick(Dt,Enemy->Brain,float(Enemy->GetVelocity().Size2D()));
    }
    if(SwordSweep.open)SweepSword();
    if(Result==DzCombat::Event::Strike && W!=SurvivalInventory::Item::WoodenSword){
        const FVector Delta=DuelTarget->StrikePoint()-GetActorLocation();
        const auto Facing=StrikeAim.chosen()?StrikeForward:GetControlRotation().Vector().GetSafeNormal2D();
        const auto Right=FVector::CrossProduct(FVector::UpVector,Facing);
        const auto Forward=(Facing+Right*(.22*StrikeAim.side)).GetSafeNormal();
        const float Aim=float(FVector::DotProduct(Delta.GetSafeNormal2D(),Forward));
        const float Damage=DzMelee::damage(W,float(Delta.Size()),Aim,FMath::Abs(Delta.Z)<120. && MonsterVisible());
        if(Damage>0){
            if(DuelFrame>0 && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZWristQA")))
                UE_LOG(LogTemp,Display,TEXT("WristQA contact=%d at=%d"),int(W),DuelFrame);
            HitMonster(Damage,Forward+Right*(.3*StrikeAim.side)+FVector::UpVector*(.45*StrikeAim.up));
        }
        else Inventory->SetNotice(TEXT("Pudło"));
    }
}

/** Offset the existing hand pose and lift the off-hand shield smoothly. */
void ASurvivalCharacter::PoseCombat(float Dt)
{
    const auto CarryItem=CombatWeapon();
    const bool SwordCarry=DzCarry::blade(CarryItem)>=0;
    const bool UsingGear=Attack.Mode!=DzCombat::Phase::Idle && Attack.Equipped==CarryItem;
    CarryMotion.tick(Dt,SwordCarry || bShieldShown,DuelTarget.IsValid() || UsingGear,
        BladeGuard.held || ShieldGuard.held || ShieldBash.active || (UsingGear && DuelTarget.IsValid()));
    if(SwordCarry && !OutsideView() && !UsingGear && !BladeGuard.held){
        const double Lower=1.-CarryMotion.at(.27,1.10);
        ToolRoot->AddRelativeLocation(FVector(-10,-33,-104)*Lower);
        ToolRoot->AddRelativeRotation(FRotator(-44.*Lower,-21.*Lower,0));
    }
    const float Extension=bShieldShown?ShieldBash.lift():0.f;
    ShieldLift=FMath::FInterpConstantTo(ShieldLift,(ShieldGuard.held || ShieldBash.active)?1.f:0.f,Dt,11.f);
    if(bShieldShown){
        const float Kick=ShieldGuard.recoil/.18f;
        const FVector GuardOffset=FVector(-8,34,25)*ShieldLift+
            FVector(35,7,3)*Extension-FVector(7,3,4)*Kick+FVector(-45,-90,-70)*(1.-CarryMotion.shieldLift());
        OffhandShield->SetRelativeLocation(ShieldRest+GuardOffset);
        RegionalShield->SetRelativeLocation(FVector(72,-50,-32)+GuardOffset);
    }
    if(DuelTarget.IsValid() && CombatWeapon()==DzCombat::Item::Fists){
        const auto Phase=Attack.Equipped==DzCombat::Item::Fists?Attack.Mode:DzCombat::Phase::Idle;
        for(int Side:{1,-1}){
            const auto Punch=DzFoot::pose(DzCombat::Item::Fists,Side==PunchSide?Phase:DzCombat::Phase::Idle,Attack.Time,Side,StrikeAim);
            auto* Hand=Side>0?GripHand.Get():LeftFist.Get();
            Hand->SetRelativeLocationAndRotation(FVector(47+Punch.x,22*Side+Punch.y,-14+Punch.z),
                FRotator(-10+8*Punch.hit,-20*Side,Side*(-12+52*Punch.hit)));
        }
        return;
    }
    if(CombatWeapon()==DzCombat::Item::WarChain && !OutsideView() && (!ChainSettled || Attack.Mode!=DzCombat::Phase::Idle)){
        ChainSettled=Attack.Mode==DzCombat::Phase::Idle;
        const auto Frame=DzMelee::motion(DzCombat::Item::WarChain,Attack.Mode,Attack.Time);
        DzForge::ChainMesh(*ForgeHeld,Frame.load,Frame.hit,Frame.follow);
    }
    if(!BladeGuard.held && (Attack.Mode==DzCombat::Phase::Idle || CombatWeapon()!=Attack.Equipped))return;
    if(BladeGuard.held || Attack.Equipped==SurvivalInventory::Item::WoodenSword){
        // Keep the pivot in the fist. TrackWrist then fits the sleeve to this motion.
        auto Cut=BladeGuard.held?
            DzCombat::BlendCut({},BladeGuard.pose(),BladeGuard.age/.09f):
            DzFinish::pose(SwordCut,SwordChain,Attack.Mode,Attack.Time);
        if(!BladeGuard.held && StrikeAim.diagonal()){
            const auto Arc=DzFoot::pose(Attack.Equipped,Attack.Mode,Attack.Time,1.,StrikeAim);
            Cut.Up+=float(Arc.z*.75);
            Cut.Pitch+=float(Arc.z*.85);
            Cut.Roll*=.7f;
        }
        const FVector Pivot=GripHand->IsVisible()?GripHand->GetRelativeLocation():HeldVisual->GetRelativeLocation();
        const FQuat Turn=FRotator(Cut.Pitch,0,Cut.Roll).Quaternion();
        const FTransform Base=ToolRoot->GetRelativeTransform();
        const FQuat Combined=Turn*Base.GetRotation();
        const FVector Wrist=Base.TransformPosition(Pivot)+FVector(Cut.Forward,Cut.Side,Cut.Up);
        ToolRoot->SetRelativeLocationAndRotation(Wrist-Combined.RotateVector(Pivot),Combined);
        return;
    }
    if(!DuelTarget.IsValid() && !SurvivalInventory::IsBow(Attack.Equipped)) return;
    const auto S=DzCombat::Stats(Attack.Equipped);
    if(Attack.Mode==DzCombat::Phase::Draw){
        const double Tension=SurvivalInventory::IsBow(Attack.Equipped)?
            DzNock::sample(Attack.Mode,Attack.Time,Attack.Power,S.Recovery).pull:Attack.Power;
        ToolRoot->AddRelativeLocation(FVector(-14,-16,11)*Tension);return;
    }
    if(S.Reach<=0) return;
    const auto Frame=DzFoot::pose(Attack.Equipped,Attack.Mode,Attack.Time,1.,StrikeAim);
    const auto Pivot=GripHand->IsVisible()?GripHand->GetRelativeLocation():HeldVisual->GetRelativeLocation();
    const auto Base=ToolRoot->GetRelativeTransform();
    const FQuat Turn=FRotator(Frame.pitch*.68,Frame.yaw*.65,Frame.y*.6).Quaternion()*Base.GetRotation();
    const auto Wrist=Base.TransformPosition(Pivot)+FVector(Frame.x,Frame.y,Frame.z);
    ToolRoot->SetRelativeLocationAndRotation(Wrist-Turn.RotateVector(Pivot),Turn);
}

/** Show health, draw percentage and a readable warning before contact. */
FString ASurvivalCharacter::DuelLabel() const
{
    if(!DuelTarget.IsValid()){
        if(!Training) return FString();
        if(Vitals->GetVitals().Health<=0) return TEXT("Porażka   |   L — wróć na arenę");
        return FString::Printf(TEXT("Y   %02d/%d     L — %s    Shift+L • Strażnicy"),SelectedMonster+1,DzNight::Count,ASurvivalBrood::Title(SelectedMonster));
    }
    if(DefeatView>0)return TEXT("DOBICIE • PORAŻKA");
    if(PlayerFall.active){
        if(FallenPlayer.IsValid() && FallenPlayer->GroundGuard.age>=0)
            return FallenPlayer->GroundGuard.kick>=0?TEXT("KOPNIĘCIE"):TEXT("BLOK • LPM KOPNIĘCIE");
        if(bShieldShown && !PlayerFall.escaped && PlayerFall.age>=1.08f)return TEXT("PPM • BLOK PRZY BRAKU MIEJSCA");
        if(PlayerFall.canRise())return Vitals->GetVitals().Stamina>=20?TEXT("X • PRZEWRÓT • A / D PRZY ŚCIANIE • 20"):TEXT("BRAK WYTRZYMAŁOŚCI");
        if(!PlayerFall.escaped || !FallenPlayer.IsValid())return TEXT("POWALENIE");
        const auto Route=FallenPlayer->RollRoute;
        if(Route==DzPlayerFall::Route::Left)return TEXT("PRZEWRÓT W LEWO");
        if(Route==DzPlayerFall::Route::Right)return TEXT("PRZEWRÓT W PRAWO");
        return TEXT("PRZEWRÓT W TYŁ");
    }
    if(bShieldShown && ShieldGuard.broken>0)return TEXT("GARDA PRZEŁAMANA • BRAK ENERGII");
    if(ShieldBash.active)return TEXT("UDERZENIE TARCZĄ");
    if(Evasion.remaining>0)return Evasion.roll?TEXT("PRZEWRÓT"):TEXT("UNIK");
    const auto& Brain=DuelTarget->Brain;
    FString State=ShieldGuard.held?TEXT("TARCZA"):TEXT("LPM — atak");
    if(Attack.Mode==DzCombat::Phase::Draw && SurvivalInventory::IsBow(Attack.Equipped) && Attack.Time<DzNock::Seat)
        State=Attack.Time<.43f?TEXT("Wyciąganie strzały"):TEXT("Zakładanie strzały");
    else if(Attack.Mode==DzCombat::Phase::Draw) State=FString::Printf(TEXT("Naciąg %d%%"),FMath::RoundToInt(100*Attack.Power));
    if(ShieldGuard.held){
        const float Cost=ShieldGuard.cost(Brain.profile());
        if(Vitals->GetVitals().Stamina<Cost)return TEXT("TARCZA • ZA MAŁO ENERGII");
        State=FString::Printf(TEXT("TARCZA • %.1f ENERGII ZA BLOK"),Cost);
    }
    const auto Current=CombatWeapon();
    const bool Sword=Current==DzCombat::Item::WoodenSword;
    if(!ShieldGuard.held && Attack.Mode!=DzCombat::Phase::Draw && Current!=DzCombat::Item::None && !Sword){
        const double Gap=FVector::Dist(GetActorLocation(),DuelTarget->StrikePoint());
        const auto Kind=DzMelee::style(Current);
        if(Current==DzCombat::Item::Fists)State=Attack.Mode==DzCombat::Phase::Idle?TEXT("PIĘŚCI • LPM"):
            PunchSide>0?TEXT("PRAWA PIĘŚĆ"):TEXT("LEWA PIĘŚĆ");
        else if(Kind==DzMelee::Style::Thrust || Kind==DzMelee::Style::Flail){
            const auto Bonus=DzMelee::multiplier(Current,float(Gap));
            if(Gap>DzCombat::Stats(Current).Reach)State=TEXT("PODEJDŹ BLIŻEJ");
            else if(Bonus<1.f)State=TEXT("ZA BLISKO");
            else if(Bonus>1.f)State=FString::Printf(TEXT("DYSTANS +%d%%"),FMath::RoundToInt(100.f*Bonus-100.f));
        }
    }
    if(BladeGuard.held)State=TEXT("GARDA MIECZEM");
    else if(!ShieldGuard.held && Sword && SwordChain.window>0)State=FString::Printf(TEXT("SERIA %d/3"),SwordChain.stage);
    if(Sword && DuelTarget->Prone.exposed())State=TEXT("DOBICIE • DÓŁ + LPM");
    if(Sword && Brain.RiposteTime>0)State=TEXT("KONTRA +50% • MIECZ");
    if(WildGroup.count>1){
        for(int32 I:WildGroup.ids)if(I>=0){
            auto* Attacker=WildActors[I].Get();
            if(!Attacker)continue;
            if(Sword && Attacker->Prone.exposed())State=TEXT("DOBICIE • DÓŁ + LPM");
            if(Sword && Attacker->Brain.RiposteTime>0)State=TEXT("KONTRA +50% • MIECZ");
            if(!Attacker->Brain.Telegraph)continue;
            return SectorWarning(Attacker);
        }
        if(DuelTarget->Sentinel.rank>=0)return FString::Printf(TEXT("Strażnicy • %d   |   %s"),WildGroup.count,*State);
        return FString::Printf(TEXT("Stado • %d   |   %s"),WildGroup.count,*State);
    }
    if(Attack.Mode==DzCombat::Phase::Windup && (StrikeAim.chosen() || AttackStep.active)){
        State=AttackStep.active?TEXT("WYPAD"):TEXT("ATAK");
        if(StrikeAim.chosen())State+=FString::Printf(TEXT(" • %s"),UTF8_TO_TCHAR(StrikeAim.label()));
    }
    if(Brain.Telegraph) State=SectorWarning(DuelTarget.Get());
    else if(DuelTarget->GuardRead.phase==DzGuard::Phase::Circle)State=TEXT("OBEJŚCIE GARDY");
    else if(Brain.Poison>0)State=TEXT("ZATRUCIE");
    return State;
}

/** Set up an isolated sandbox. Re-entry after defeat restores vitals and arrows. */
void ASurvivalCharacter::PrepareArena()
{
    if(!Inventory || !Vitals || !Valley.IsValid() || !Controller || GetNetMode()!=NM_Standalone) return;
    Training=true;
    Vitals->Vitals.Health=100.f;
    Vitals->Vitals.Stamina=100.f;
    Vitals->OnVitalsUpdated.Broadcast();
    EnableSandbox();
    Inventory->RequestArsenal();
    // The film uses the bow and sword only. Leave a slot for the displaced
    // wooden shield so the normal victory reward still fits.
    int32 CaptureRank=-1;
    const bool Recording=FParse::Param(FCommandLine::Get(),TEXT("DuelQA"))
        && FParse::Value(FCommandLine::Get(),TEXT("ShieldFilm="),CaptureRank)
        && CaptureRank>=0 && CaptureRank<10;
    for(auto Type:{ESurvivalItem::Branch,ESurvivalItem::Stone}){
        if(Recording && Type==ESurvivalItem::Stone)continue;
        const int32 Count=Inventory->CountItem(Type);
        const int32 Supply=Type==ESurvivalItem::Branch?10:4;
        if(Count<Supply) Inventory->AddItem(Type,Supply-Count);
    }
    GetCharacterMovement()->StopMovementImmediately();
    SetActorLocation(Valley->ValleyOrigin+FVector(20000,0,110),false,nullptr,ETeleportType::TeleportPhysics);
    Controller->SetControlRotation(FRotator::ZeroRotator);
    EquipWeapon();
    Inventory->SetNotice(TEXT("Arena   L — walka   LPM — atak   PPM — blok"));
}

/** Play a real shot, shield defense and sword finish with the packaged input map. */
void ASurvivalCharacter::DuelCheck()
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC || !bStyleStarted || !Inventory || !Valley.IsValid()) return;
    const bool Lesnik=FParse::Param(FCommandLine::Get(),TEXT("LesnikQA"));
    const int32 Frame=++DuelFrame;
    const int32 T=Lesnik && Frame>=45 ? (Frame<165 ? 44 : Frame-120) : Frame;
    if(Lesnik){
        if(Frame==52){ WalkDemo=true; TargetCameraDistance=156.f; }
        if(Frame==135) WalkDemo=false;
        if(Frame==42 || Frame==124 || Frame==161 || Frame==210 || Frame==244 || Frame==258 || Frame==261){
            UE_LOG(LogTemp,Display,TEXT("LesnikQA %d held=%s quiver=%d arrow=%d string=%d"), Frame,*GetNameSafe(HeldVisual->GetStaticMesh()),int(BackQuiver->IsVisible()),int(NockedArrow->IsVisible()),int(StringTop->IsVisible() && StringBottom->IsVisible() && StringTop->GetStaticMesh() && StringBottom->GetStaticMesh()));
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),FString::Printf(TEXT("Lesnik-%d.png"),Frame)),false,false);
        }
    }
    const auto Key=[&](FKey Button,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Button,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,0));
    };
    const auto Tap=[&](FKey Button){Key(Button,true);Key(Button,false);};
    if(T==8) Tap(EKeys::Enter);
    if(T==35) Tap(EKeys::Eight);
    int32 Variant=0;
    FParse::Value(FCommandLine::Get(),TEXT("DuelForm="),Variant);
    if(T>=36 && T<36+FMath::Clamp(Variant,0,3)) Tap(EKeys::Y);
    if(T==45) Tap(EKeys::L);
    // Isolated packaged check. Probe the actual moving demon without changing its health.
    if(T==52 && FParse::Param(FCommandLine::Get(),TEXT("ZoneQA"))){
        uint32 Mask=0;
        if(DuelTarget.IsValid()){
            const auto Space=DuelTarget->GetActorTransform();
            for(int32 Height=-80;Height<=108 && Mask!=31;Height+=12){
                for(int32 Side:{0,-18,18,-34,34,-47,47}){
                    const auto Point=Space.TransformPosition(FVector(54,Side,Height));
                    const auto Shot=DuelTarget->LocateArrow(Point,-DuelTarget->GetActorForwardVector());
                    if(Shot.Triangle.X>=0)Mask|=1u<<int32(Shot.Zone);
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("ZoneQA mask=%u"),Mask);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(T==55) Key(EKeys::LeftMouseButton,true);
    if(T==135) Key(EKeys::LeftMouseButton,false);
    // Optional standalone DuelQA recording. Keep bow input and hit resolution unchanged.
    int32 FilmRank=-1;
    const bool FilmShield=FParse::Value(FCommandLine::Get(),TEXT("ShieldFilm="),FilmRank)
        && FilmRank>=0 && FilmRank<10 && Training;
    if(FilmShield && T==155){
        const auto Gear=SurvivalInventory::ShieldAt(FilmRank);
        const int32 TargetSlot=int32(SurvivalEquipment::Slot::Shield);
        Inventory->AddItem(static_cast<ESurvivalItem>(Gear),1);
        for(int32 I=0;I<SurvivalInventory::Slots;++I){
            if(Inventory->GetSlot(I).Type==Gear && Inventory->EquipTo(I,TargetSlot))break;
        }
        if(Inventory->GetWorn(TargetSlot)!=static_cast<ESurvivalItem>(Gear)){
            UE_LOG(LogTemp,Error,TEXT("ShieldFilm equip failed"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("ShieldFilm equipped=%d"),FilmRank);
    }
    // This standalone camera test uses normal equipment and the in-game character mesh.
    const bool CastFilm=FilmShield && FParse::Param(FCommandLine::Get(),TEXT("DZCastFilm"));
    // Optional regional armour and cosmetic cut for the standalone duel camera.
    int32 FilmRegion=-1,FilmCut=0;
    if(CastFilm && GetNetMode()==NM_Standalone){
        FParse::Value(FCommandLine::Get(),TEXT("DZFilmRegion="),FilmRegion);
        FParse::Value(FCommandLine::Get(),TEXT("DZFilmCut="),FilmCut);
    }
    const auto FilmPiece=[&](int32 ClassId,int32 PartId){
        return FilmRegion>=0 && FilmRegion<10?SurvivalInventory::RegionalPart(FilmRegion,ClassId,PartId):
            SurvivalInventory::HarnessAt(ClassId,PartId);
    };
    if(CastFilm && T==12){
        namespace A=SurvivalAvatar;
        const int32 Part=FilmRank%6;
        static constexpr int32 Haircuts[]={4,6,5,1,3,5};
        static constexpr int32 Beards[]={0,2,0,3,0,1};
        static constexpr int32 HairColors[]={2,1,3,0,1,4};
        Appearance=A::Profile{};
        Appearance.Set(A::Body,Part%2);
        Appearance.Set(A::Height,Part%2?7:4);
        Appearance.Set(A::Build,Part%2?5:3);
        Appearance.Set(A::Skin,1+Part%4);
        Appearance.Set(A::Hair,Haircuts[Part]);
        Appearance.Set(A::Dye,HairColors[Part]);
        Appearance.Set(A::Beard,Beards[Part]);
        Appearance.Set(A::Tunic,Part);
        Appearance.Set(A::Eyes,Part);
        int32 Kit=-1;
        if(GetNetMode()==NM_Standalone && FParse::Value(FCommandLine::Get(),TEXT("DZArmourFilm="),Kit)
            && Kit>=0 && Kit<3){
            if(FilmCut>=0 && FilmCut<=4)Inventory->Outfit.ArmourCut=FilmCut;
            for(int32 SlotId=0;SlotId<6;++SlotId){
                const auto Piece=FilmPiece(Kit,SlotId);
                if(Inventory->Model.Add(Piece,1)!=1)break;
                for(int32 I=0;I<SurvivalInventory::Slots;++I){
                    if(Inventory->GetSlot(I).Type==Piece && Inventory->EquipTo(I,SlotId))break;
                }
            }
        }else{
            Inventory->AddItem(ESurvivalItem::Tunic,1);
            for(int32 I=0;I<SurvivalInventory::Slots;++I){
                if(Inventory->GetSlot(I).Type==SurvivalInventory::Item::Tunic &&
                    Inventory->EquipTo(I,int32(SurvivalEquipment::Slot::Chest)))break;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("CastFilm part=%d body=%d hair=%d beard=%d"),Part,Part%2,Haircuts[Part],Beards[Part]);
    }
    if(T==165) Tap(EKeys::Seven);
    const bool BeastFilm=FilmShield && GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("DZBeastFilm"));
    if(BeastFilm && T%15==0 && DuelTarget.IsValid()){
        UE_LOG(LogTemp,Display,TEXT("BeastQA t=%d form=%d speed=%.1f warning=%d"),
            T,Variant,DuelTarget->GetVelocity().Size2D(),int(DuelTarget->Brain.Telegraph));
    }
    const bool WristFilm=FilmShield && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZWristQA"));
    const bool DrawFilm=WristFilm && FParse::Param(FCommandLine::Get(),TEXT("DZDrawQA"));
    int32 CarryView=-1;
    const bool FilmCarry=WristFilm && FParse::Value(FCommandLine::Get(),TEXT("DZCarryQA="),CarryView);
    if(FilmShield && T==(FilmCarry?165:(BeastFilm || DrawFilm)?50:170) && FParse::Param(FCommandLine::Get(),TEXT("ShieldSide"))){
        WalkDemo=true;
        SideView=true;
        UpdateCameraZoom(GetWorld()->GetDeltaSeconds());
    }
    const bool CaptureWrist=FilmCarry?(T>=165 && (CarryView==0 || T<251 || KillFrame)):DrawFilm?(T>=50 && T<=164):T>=228;
    if(FilmShield && (WristFilm?CaptureWrist:(T>=(BeastFilm?54:180) && T%2==0)) && (!KillFrame || (CastFilm && T<KillFrame+(FilmCarry?155:44)))){
        const FString File=FString::Printf(TEXT("shield-%d-%04d.png"),FilmRank,T);
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),File),false,false);
        if(ShieldGuard.held && ShieldGuard.gear==SurvivalInventory::ShieldAt(FilmRank))
            UE_LOG(LogTemp,Display,TEXT("ShieldFilm guarding=%d frame=%d"),FilmRank,T);
    }
    // Keep the approach visible, then use a sustained guard during the tell.
    if(!BlockConfirmed && !ShieldGuard.held && DuelTarget.IsValid() && DuelTarget->Brain.Telegraph)
        Key(EKeys::RightMouseButton,true);
    if(DuelTarget.IsValid()){
        const double Focus=T>170 && Variant>0?28.:0.;
        const FVector Aim=DuelTarget->GetActorLocation()+FVector(0,0,Focus)-(FilmShield && SideView?GetPawnViewLocation():FollowCamera->GetComponentLocation());
        PC->SetControlRotation(Aim.Rotation());
    }
    const bool BowFinish=FParse::Param(FCommandLine::Get(),TEXT("DuelBowFinish"));
    if(BlockConfirmed){
        if(ShieldGuard.held) Key(EKeys::RightMouseButton,false);
        else if(WristFilm && !DrawFilm && DuelTarget.IsValid() && CombatWeapon()==DzCombat::Item::WoodenSword &&
            (FParse::Param(FCommandLine::Get(),TEXT("DZAxeQA")) || FParse::Param(FCommandLine::Get(),TEXT("DZSpearQA")))){
            const auto RequestedGear=FParse::Param(FCommandLine::Get(),TEXT("DZAxeQA"))?DzCombat::Item::BattleAxe:DzCombat::Item::StoneSpear;
            for(int32 I=0;I<SurvivalInventory::Slots;++I){
                if(Inventory->GetSlot(I).Type==RequestedGear && Inventory->EquipTo(I,int32(SurvivalEquipment::Slot::Weapon))){
                    Tap(EKeys::Seven);
                    UE_LOG(LogTemp,Display,TEXT("WristQA equipped=%d at=%d"),int(CombatWeapon()),T);
                    break;
                }
            }
        }
        else if(BowFinish && DuelTarget.IsValid() && DuelTarget->Brain.Health<=54.f){
            // Drive the same weapon switch, draw and release as a player.
            if(!FinalDrawFrame && Attack.Mode==DzCombat::Phase::Idle){Tap(EKeys::Eight);FinalDrawFrame=T;}
            if(FinalDrawFrame && T==FinalDrawFrame+5) Key(EKeys::LeftMouseButton,true);
            if(FinalDrawFrame && T==FinalDrawFrame+85) Key(EKeys::LeftMouseButton,false);
        }
        else if(DuelTarget.IsValid() && T%18==0) Tap(EKeys::LeftMouseButton);
    }
    // Widen the shot in the automated replay only, keeping manual controls untouched.
    if(FilmCarry && (T==167 || T==248 || (KillFrame && T==KillFrame+150))){
        UE_LOG(LogTemp,Display,TEXT("CarryQA frame=%d clock=%.3f shield=%d blade=%d"),T,CarryMotion.time,int(bShieldShown),int(CombatWeapon()));
    }
    if(!FilmCarry && KillFrame && T<KillFrame+145){
        if(T<KillFrame+45)
        AddMovementInput(-GetControlRotation().Vector().GetSafeNormal2D(),.64f);
        const FVector Site=FallFocus;
        const auto Aim=(Site-FollowCamera->GetComponentLocation()).Rotation();
        PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),Aim,GetWorld()->GetDeltaSeconds(),12.f));
    }
    // Capture only the offscreen game viewport for the opt-in packaged QA run.
    if(FParse::Param(FCommandLine::Get(),TEXT("DuelCapture")) && (T>=180 && T%3==0)){
        const FString FrameFile=FPaths::Combine(FPlatformProcess::BaseDir(),FString::Printf(TEXT("DuelQA-%d.png"),T));
        FScreenshotRequest::RequestScreenshot(FrameFile,false,false);
    }
    if(T%60==0){
        UE_LOG(LogTemp,Display,TEXT("DuelQA frame=%d training=%d weapon=%d hp=%.0f range=%.0f shot=%d block=%d"),
            T,int(Training),int(CombatWeapon()),DuelTarget.IsValid()?DuelTarget->Brain.Health:0.f,
            DuelTarget.IsValid()?double(GetDistanceTo(DuelTarget.Get())):0.,int(ShotConfirmed),int(BlockConfirmed));
    }
    if((KillFrame && T>=KillFrame+165 && ShotConfirmed && BlockConfirmed && !DuelTarget.IsValid()) || T>=1200){
        const bool Passed=Training && int(SelectedMonster)==Variant && ShotConfirmed && BlockConfirmed && !DuelTarget.IsValid()
            && Inventory->CountItem(ESurvivalItem::Gold)==1 && Inventory->CountItem(ESurvivalItem::Branch)==(BowFinish?8:9);
        int32 Kit=-1;
        if(CastFilm && GetNetMode()==NM_Standalone && FParse::Value(FCommandLine::Get(),TEXT("DZArmourFilm="),Kit)){
            int32 WornCount=0;
            if(Kit>=0 && Kit<3)for(int32 SlotId=0;SlotId<6;++SlotId){
                if(Inventory->WornId(SlotId)==FilmPiece(Kit,SlotId))++WornCount;
            }
            UE_LOG(LogTemp,Display,TEXT("ArmourFilm kit=%d worn=%d cut=%d region=%d guard=%d"),
                Kit,WornCount,Inventory->ArmourCutIndex(),FilmRegion,Inventory->ArmourGuard());
        }
        if(FilmShield)UE_LOG(LogTemp,Display,TEXT("ShieldFilm reward=%d branches=%d"),
            Inventory->CountItem(ESurvivalItem::Gold),Inventory->CountItem(ESurvivalItem::Branch));
        UE_LOG(LogTemp,Display,TEXT("DuelQA result=%s form=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),int(SelectedMonster));
        FPlatformMisc::RequestExit(false);
    }
}
