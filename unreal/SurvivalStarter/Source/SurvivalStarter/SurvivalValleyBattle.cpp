#include "SurvivalCharacter.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "SurvivalBrood.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalValleyTactics.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

/** Prefer telegraphed threats and exposed targets without changing the combat focus. */
ASurvivalBrood* ASurvivalCharacter::BattleAim(float Dt,int32& Nearby)
{
    ASurvivalBrood* Best=nullptr;
    float Score=1.e6f;
    for(int32 I:WildGroup.ids){
        if(!WildActors.IsValidIndex(I))continue;
        auto* Guard=WildActors[I].Get();
        if(!Guard || Guard->Brain.Health<=0 || !MonsterVisible(Guard))continue;
        const float Range=GetDistanceTo(Guard);
        const auto Direction=(Guard->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
        const float Facing=float(FVector::DotProduct(Direction,GetControlRotation().Vector()));
        if(Range<200 && Facing>.4f)++Nearby;
        const float Value=Range-Facing*72-(Guard->Brain.Telegraph?450.f:0.f)
            -(Guard->Prone.exposed()?250.f:0.f)-(Guard->Brain.RiposteTime>0?130.f:0.f);
        if(Value<Score){Best=Guard;Score=Value;}
    }
    if(!Best)Best=DuelTarget.Get();
    if(Best && !PlayerFall.active && DefeatView<=0){
        FVector Point=Best->Prone.exposed()?Best->PhysicalHip():Best->GetActorLocation()+FVector(0,0,29);
        auto Aim=(Point-GetPawnViewLocation()).Rotation();
        Aim.Pitch=FMath::Clamp(Aim.Pitch,-44.,20.);
        Controller->SetControlRotation(FMath::RInterpConstantTo(GetControlRotation(),Aim,Dt,235.f));
    }
    return Best;
}

/** Submit changes to held keys once. Attacks still pay, sweep and resolve in TickDuel. */
void ASurvivalCharacter::BattleInput(ASurvivalBrood* Subject,int32 Nearby)
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC)return;
    TArray<FKey> Keys;
    using M=DzTactics::Move;
    M Choice=M::Wait;
    bool Click=false;
    if(Subject && PlayerFall.active){
        if(PlayerFall.canRise())Keys.Add(EKeys::X);
        Keys.Add(EKeys::RightMouseButton);
        if(FallenPlayer.IsValid() && FallenPlayer->GroundGuard.age>=0)Keys.Add(EKeys::LeftMouseButton);
    }else if(Subject && DefeatView<=0){
        const auto& B=Subject->Brain;
        const float Range=GetDistanceTo(Subject);
        if(B.Telegraph && !BattleWarned)++BattleWarnings;
        BattleWarned=B.Telegraph;
        const float Dot=float(FVector::DotProduct(GetControlRotation().Vector().GetSafeNormal2D(),
            (Subject->GetActorLocation()-GetActorLocation()).GetSafeNormal2D()));
        if(CombatWeapon()==DzCombat::Item::HuntingBow){
            if(Attack.Mode==DzCombat::Phase::Draw){
                if(Attack.Time<.74f && Range>290)Keys.Add(EKeys::LeftMouseButton);
                else BattleShot=true;
            }else if(BattleShot || Range<235 || AmmoSlot(CombatWeapon())<0)EquipWeapon();
            else if(Dot>.95f)Keys.Add(EKeys::LeftMouseButton);
        }else{
            const bool Free=Attack.Mode==DzCombat::Phase::Idle && !ShieldBash.active && Evasion.remaining<=0;
            Choice=DzTactics::decide({Range,Vitals->GetVitals().Stamina,B.Telegraph?B.Delay:-1.f,
                Free,Subject->Prone.remaining>0,Subject->Prone.exposed(),bShieldShown,
                ShieldBash.cooldown<=0,Evasion.cooldown<=0,B.RiposteTime>0,BattleWarnings,Nearby});
            if(Dot<.84f && Choice!=M::Retreat)Choice=M::Wait;
            if(Choice==M::Approach || Choice==M::Bash)Keys.Add(EKeys::W);
            if(Choice==M::Retreat || Choice==M::Roll)Keys.Add(EKeys::S);
            if(Choice==M::Roll)Keys.Add(EKeys::X);
            if(Choice==M::Slip){Keys.Add(EKeys::LeftAlt);Keys.Add(EKeys::A);}
            if(Choice==M::Shield || Choice==M::Bash)Keys.Add(EKeys::RightMouseButton);
            if(Choice==M::Blade)Keys.Add(EKeys::MiddleMouseButton);
            if(Choice==M::Finish)Keys.Add(EKeys::Down);
            if(Choice==M::Blade){
                const auto Cut=IncomingSector(Subject);
                Keys.Add(Cut==DzFinish::Cut::Left?EKeys::Left:Cut==DzFinish::Cut::Right?EKeys::Right:
                    Cut==DzFinish::Cut::Up?EKeys::Up:EKeys::Down);
            }
            if(Choice==M::Slash && Nearby<2 && BattleSwings%4==3)Keys.Add(EKeys::Up);
            if(Choice==M::Slash && Nearby<2 && BattleSwings%4==2)Keys.Add(EKeys::Left);
            if(Choice==M::Slash && Nearby<2 && BattleSwings%4==1)Keys.Add(EKeys::Right);
            Click=Choice==M::Bash || Choice==M::Finish || Choice==M::Slash;
        }
    }
    if(Click && !BattleKeys.Contains(EKeys::LeftMouseButton))Keys.Add(EKeys::LeftMouseButton);
    PreviousBattleKeys=BattleKeys;
    BattleKeys=Keys;
    if(CombatHeld(EKeys::W))MoveForward(1);
    if(CombatHeld(EKeys::S))MoveForward(-1);
    if(CombatHeld(EKeys::A))MoveRight(-1);
    if(CombatPressed(EKeys::LeftMouseButton) && !PlayerFall.active)TryCombat();
}

/** The automated player uses the same actions without depending on OS focus. */
bool ASurvivalCharacter::CombatHeld(FKey Key)const
{
    if((FieldCaptured || Atlas || bTownPanel || bInventoryOpen || SheetVisible()) && Key.IsMouseButton())return false;
    if(BattleLive)return BattleKeys.Contains(Key);
    const auto* PC=Cast<APlayerController>(Controller);
    return PC && PC->IsInputKeyDown(Key);
}

/** Keep held movement separate from single-press combat actions. */
bool ASurvivalCharacter::CombatPressed(FKey Key)const
{
    if((FieldCaptured || Atlas || bTownPanel || bInventoryOpen || SheetVisible()) && Key.IsMouseButton())return false;
    if(BattleLive)return BattleKeys.Contains(Key) && !PreviousBattleKeys.Contains(Key);
    const auto* PC=Cast<APlayerController>(Controller);
    return PC && PC->WasInputKeyJustPressed(Key);
}

/** Use simulation time, independent of GPU screenshot and disk latency. */
void ASurvivalCharacter::RecordOrcVoice(int32 Rank,DzVoice::Call Cue,const std::vector<int16_t>& PCM)
{
    if(!BattleLive || BattleDone)return;
    const int32 At=FMath::RoundToInt((GetWorld()->GetTimeSeconds()-VoiceOrigin)*25.);
    BattleAudio.submit(At,Rank,PCM);
    UE_LOG(LogTemp,Display,TEXT("OrcVoice onset=%d rank=%d cue=%d samples=%d"),At,Rank,int(Cue),int32(PCM.size()));
}

/** One continuous sequence, including the first approach and the outcome. */
void ASurvivalCharacter::BattleRecord()
{
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("ValleyBattle"));
    if(!BattleFrames)IFileManager::Get().MakeDirectory(*Folder,true);
    if(BattleTail<=36){
        const FString Name=Folder/FString::Printf(TEXT("valley%05d.png"),BattleFrames++);
        FScreenshotRequest::RequestScreenshot(Name,false,false);
    }
    if((BattleFrames%30==0 && BattleTail<=36) || BattleTail==1){
        UE_LOG(LogTemp,Display,TEXT("ValleyLive frame=%d guards=%d hp=%.0f energy=%.0f weapon=%d shot=%d swings=%d threats=%d"),
            BattleFrames,WildGroup.count,Vitals->GetVitals().Health,Vitals->GetVitals().Stamina,
            int(CombatWeapon()),int(ShotConfirmed),BattleSwings,BattleWarnings);
    }
    if(BattleTail>42 || BattleFrames>=1800){
        BattleDone=true;
        if(FParse::Param(FCommandLine::Get(),TEXT("DZOrcs"))){
            const auto Mixed=BattleAudio.mix(BattleFrames);
            TArray<uint8> Raw;
            Raw.Append(reinterpret_cast<const uint8*>(Mixed.data()),int32(Mixed.size()*sizeof(int16)));
            if(!FFileHelper::SaveArrayToFile(Raw,*(Folder/TEXT("OrcVoices.pcm"))))
                UE_LOG(LogTemp,Error,TEXT("Cannot write OrcVoices.pcm"));
        }
        UE_LOG(LogTemp,Display,TEXT("ValleyLive END frames=%d guards=%d hp=%.0f"),BattleFrames,WildGroup.count,Vitals->GetVitals().Health);
        FPlatformMisc::RequestExit(false);
    }
}

/** Enter the real valley, take a sandbox loadout and invoke the ordinary three-guard encounter. */
void ASurvivalCharacter::ValleyBattle(float Dt)
{
    if(BattleDone)return;
    ++BattleTicks;
    if(!BattleLive && BattleTicks>480){
        UE_LOG(LogTemp,Error,TEXT("ValleyLive start failed valley=%d weapon=%d group=%d"),int(Valley.IsValid()),int(CombatWeapon()),WildGroup.count);
        BattleDone=true;FPlatformMisc::RequestExit(false);return;
    }
    if(!Controller || !Inventory || !Vitals || !Valley.IsValid() || !bStyleStarted)return;
    if(bStartingStyle){EnterWorld();return;}
    if(!BattleLive){
        if(BattleTicks==35){
            EnableSandbox();OpenArmory();
            if(Inventory->CountItem(ESurvivalItem::Branch)<1)Inventory->AddItem(ESurvivalItem::Branch,1);
            EquipBackupWeapon();
            if(CombatWeapon()==DzCombat::Item::None)EquipWeapon();
        }
        if(BattleTicks<100 || BattleTicks%12!=4 || CombatWeapon()==DzCombat::Item::None)return;
        if(WildGroup.count==0)StartSentinels();
        if(WildGroup.count!=3 || !DuelTarget.IsValid() || DuelTarget->Sentinel.rank<0){
            Controller->SetControlRotation(FRotator(0,GetControlRotation().Yaw+29.,0));return;
        }
        VoiceOrigin=GetWorld()->GetTimeSeconds();
        BattleLive=true;
        UE_LOG(LogTemp,Display,TEXT("ValleyLive START guards=3 position=%s"),*GetActorLocation().ToString());
    }
    if(WildGroup.count==0 || Vitals->GetVitals().Health<=0 || BattleTail>0)++BattleTail;
    int32 Nearby=0;
    auto* Subject=BattleTail?nullptr:BattleAim(Dt,Nearby);
    BattleInput(Subject,Nearby);
    BattleRecord();
}
