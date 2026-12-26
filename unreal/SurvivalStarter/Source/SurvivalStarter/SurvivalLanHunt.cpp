#include "SurvivalCharacter.h"
#include "Misc/Paths.h"
#include "SurvivalBrood.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalEcology.h"
#include "SurvivalPatrol100.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

namespace {
bool HuntEnabled(){return FParse::Param(FCommandLine::Get(),TEXT("DZLanHunt"));}
bool HuntQA(){return FParse::Param(FCommandLine::Get(),TEXT("DZCoopQA"));}
void HuntPhoto(int Zone,bool Server,int Frame){
    auto D=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("LAN10"));
    IFileManager::Get().MakeDirectory(*D,true);
    auto File=D/FString::Printf(TEXT("L%02d_%s_%d.png"),Zone,Server?TEXT("host"):TEXT("guest"),Frame);
    FScreenshotRequest::RequestScreenshot(File,false,false);
}
}
void ASurvivalCharacter::ServerHunt_Implementation(int32 Round,int32 Command,int32 Token){
    if(!HuntEnabled()||GetNetMode()!=NM_ListenServer||!Controller||IsLocallyControlled())return;
    if(Command==0){HuntReady=true;return;}
    HuntInput(Round,Command,Token);
}
void ASurvivalCharacter::HuntInput(int32 Round,int32 Command,int32 Token){
    auto* Lead=IsLocallyControlled()?this:HuntPartner.Get();
    if(!Lead||!HasAuthority()||!Lead->HuntPartner.IsValid()||Round!=Lead->HuntZone||!Vitals)return;
    if(this!=Lead && Command==2 && Lead->HuntPhase==1 && Token==Lead->HuntToken){Lead->HuntAck=1;return;}
    if(this!=Lead && Command==3 && Lead->HuntPhase==3 && Token==Lead->HuntToken){Lead->HuntAck=3;return;}
    if(Command!=1||Lead->HuntPhase!=2||HuntDelay>0||Vitals->Vitals.Health<=0||Vitals->Vitals.Stamina<8)return;
    auto* B=Lead->DuelTarget.Get();
    if(!B||B->PatrolModel!=Token||B->Brain.Health<=0||Lead->WildGroup.find(Lead->WildDuel)<0)return;
    auto Delta=B->GetActorLocation()-GetActorLocation();
    if(Delta.Size()>235.||FVector::DotProduct(GetControlRotation().Vector().GetSafeNormal2D(),Delta.GetSafeNormal2D())<.38||!MonsterVisible(B))return;
    HuntDelay=.49f;Vitals->Vitals.Stamina-=8;
    const auto Before=B->Brain.Health;
    const int Remaining=Lead->WildGroup.count;
    Lead->HitMonster(56.f,Delta.GetSafeNormal2D(),false);
    if(B->Brain.Health<Before||B->Brain.Returned)++HuntHits;
    if(Lead->WildGroup.count<Remaining && Lead->WildGroup.count){
        Lead->RefreshPack();
        if(Lead->DuelTarget.IsValid()&&Lead->WildGroup.find(Lead->WildDuel)>=0)++Lead->HuntSwitch;
        else ++Lead->HuntLost;
    }
    UE_LOG(LogTemp,Display,TEXT("LAN10 hit zone=%d host=%d model=%d before=%.0f after=%.0f left=%d"),Round,int(this==Lead),Token,Before,B->Brain.Health,Lead->WildGroup.count);
}
// The client reconstructs only display actors. Position, health and decisions originate on the host.
void ASurvivalCharacter::ClientHunt_Implementation(const TArray<int32>& Data){
    if(HasAuthority()||!HuntEnabled()||Data.Num()!=33||!Vitals)return;
    if(HuntZone!=Data[0] || (Data[1]==1 && HuntPhase==3)){
        for(auto& P:HuntBodies)if(P.IsValid())P->Destroy();
        HuntShot=HuntSent=0;HuntTime=0;HuntZone=Data[0];Attack={};
    }
    HuntData=Data;HuntPhase=Data[1];Vitals->Vitals.Health=Data[4];Vitals->Vitals.Stamina=Data[5];
    DuelTarget.Reset();
    for(int J=0;J<3;++J){
        int I=9+8*J;
        auto* B=HuntBodies[J].Get();
        if(!B && Data[I+2]>0){
            FActorSpawnParameters Args;Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            B=GetWorld()->SpawnActor<ASurvivalBrood>(ASurvivalBrood::StaticClass(),GetActorLocation(),FRotator::ZeroRotator,Args);
            if(!B||!B->Configure(Data[I+1],Data[I])){UE_LOG(LogTemp,Error,TEXT("LAN10 configure failed"));return;}
            B->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            B->GetCharacterMovement()->DisableMovement();HuntBodies[J]=B;
        }
        if(!B)continue;
        B->SetActorLocationAndRotation(FVector(Data[I+3],Data[I+4],Data[I+5]),FRotator(0,Data[I+6],0));
        if(B->Brain.Health>0 && Data[I+2]<=0)B->Defeat(FVector::ForwardVector,56);
        B->Brain.Health=Data[I+2];B->Brain.Telegraph=Data[I+7]>0;B->Brain.Delay=Data[I+7]*.001f;
        if(Data[2]==B->PatrolModel && B->Brain.Health>0)DuelTarget=B;
    }
}
void ASurvivalCharacter::HuntTick(float Dt){
    if(!Vitals||!Inventory)return;
    if(!IsLocallyControlled()){
        AnimateRider(Dt,GetVelocity().Size2D());return;
    }
    auto* PC=Cast<APlayerController>(Controller);if(!PC)return;
    if(!Valley.IsValid())for(TActorIterator<ASurvivalSceneryActor> It(GetWorld());It;++It)if(It->Expanded){Valley=*It;break;}
    if(!Valley.IsValid())return;
    const bool Host=HasAuthority();
    const bool Auto=HuntQA();
    HuntTime+=Dt;HuntDelay=FMath::Max(0.f,HuntDelay-Dt);HuntSwing=FMath::Max(0.f,HuntSwing-Dt);
    if(!Host&&!HuntAsked){ServerHunt(0,0,0);HuntAsked=true;UE_LOG(LogTemp,Display,TEXT("LAN10 guest ready origin=%s"),*Valley->ValleyOrigin.ToString());}
    if(Host){
        if(Auto && HuntPhase==4){if(HuntTime>2)FPlatformMisc::RequestExit(false);return;}
        auto* Mate=HuntPartner.Get();
        if(!Mate||!Mate->Controller){
            if(HuntPhase){ClearWildlife();HuntPhase=0;HuntZone=0;HuntPartner.Reset();}
            for(TActorIterator<ASurvivalCharacter> It(GetWorld());It;++It)if(*It!=this && It->Controller && It->HuntReady){
                Mate=*It;HuntPartner=Mate;Mate->HuntPartner=this;break;
            }
            if(!HuntPartner.IsValid())return;
        }
        Mate->HuntDelay=FMath::Max(0.f,Mate->HuntDelay-Dt);
        if(HuntPhase==4)return;
        if(!HuntPhase || (HuntPhase==3 && HuntAck==3 && HuntTime>.7f)){
            if(!Auto && HuntPhase==3 && WildGroup.count>0)--HuntZone;
            if(HuntZone==10){
                HuntPhase=4;HuntTime=0;HuntData[1]=4;Mate->ClientHunt(HuntData);
                UE_LOG(LogTemp,Display,TEXT("LAN10 complete host"));return;
            }
            for(auto& P:HuntBodies)if(P.IsValid())P->Destroy();
            ClearWildlife();DuelTarget.Reset();Wildlife=MakeShared<DzEco::World>();Wildlife->seedHunts();
            WildActors.SetNum(DzEco::Population+DzEco::Slots);
            int K=DzHabitat::Order[HuntZone++],G=0;while(G<9&&DzHabitat::PackSize(K,G)!=3)++G;
            if(G==9)return;
            HuntBase=Wildlife->patrols[K][G]*DzEco::Slots;
            HuntPhase=1;HuntTime=HuntSend=0;HuntAck=HuntShot=HuntLost=HuntSwitch=0;
            HuntToken=1000*HuntZone;Attack={};
            auto C=DzHabitat::Centre(K);
            for(auto* Player:{this,Mate}){
                DzEco::Point P{float(C.x),float(C.y+(Player==this?-62:62))};
                Player->GetCharacterMovement()->StopMovementImmediately();
                auto Site=WildSite(P)+FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4);
                Player->SetActorLocationAndRotation(Site,FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
                Player->Controller->SetControlRotation(FRotator::ZeroRotator);
                if(Player==Mate)if(auto* RemotePC=Cast<APlayerController>(Mate->Controller))RemotePC->ClientSetLocation(Site,FRotator::ZeroRotator);
                Player->Vitals->Vitals.Health=Player->Vitals->Vitals.Stamina=100;Player->HuntHits=0;Player->HuntDelay=0;
                Player->ForceNetUpdate();
            }
            for(int J=0;J<3;++J){
                auto& A=Wildlife->animals[HuntBase+J];A.pos={float(C.x+(J?184:161)),float(C.y+(J==0?0:J==1?-157:157))};
                auto* B=CreateWildActor(HuntBase+J);if(!B)return;
                B->SetReplicates(false);B->SetActorRotation(FRotator(0,180,0));HuntBodies[J]=B;
                HuntToken+=B->PatrolModel;
            }
            EngageWild(HuntBase);
            UE_LOG(LogTemp,Display,TEXT("LAN10 start zone=%d count=%d token=%d origin=%s"),HuntZone,WildGroup.count,HuntToken,*Valley->ValleyOrigin.ToString());
        }
        if(HuntPhase==1 && HuntAck==1 && HuntTime>.55f){HuntPhase=2;HuntTime=0;HuntSend=0;}
        if(HuntPhase==2){
            auto V=PackView();const int Turn=WildGroup.choose(V,Dt);
            bool Locked=false,Chasing=false;
            for(int J=0;J<3;J++)if(WildGroup.ids[J]>=0){
                auto* B=HuntBodies[J].Get();if(!B){++HuntLost;continue;}
                auto* Victim=(J==2||(!J&&HuntZone%2==0))?Mate:this;
                if(Victim->Vitals->Vitals.Health<=0)Victim=Victim==this?Mate:this;
                Victim->TickMonster(Dt,B,Turn==J||WildGroup.count==1,WildGroup.wing(J));
                if(Turn==J){Locked=B->Brain.Telegraph||B->GuardRead.phase!=DzGuard::Phase::Ready;Chasing=B->Brain.Delay<=0&&!B->Brain.Stunned;}
            }
            WildGroup.finish(Locked,Chasing);
            if(WildGroup.count && !DuelTarget.IsValid())++HuntLost;
            if(!WildGroup.count || (Vitals->Vitals.Health<=0 && Mate->Vitals->Vitals.Health<=0) || (Auto&&HuntTime>38)){
                HuntPhase=3;HuntAck=0;HuntSend=HuntTime=0;
                HuntToken+=HuntHits*100+Mate->HuntHits;
                int Dead=0;for(int J=0;J<3;++J)if(Wildlife->animals[HuntBase+J].state==DzEco::Mode::Dead)++Dead;
                UE_LOG(LogTemp,Display,TEXT("LAN10 end zone=%d dead=%d left=%d changes=%d lost=%d hostHits=%d guestHits=%d hostHP=%d guestHP=%d token=%d"),HuntZone,Dead,WildGroup.count,HuntSwitch,HuntLost,HuntHits,Mate->HuntHits,int(Vitals->Vitals.Health),int(Mate->Vitals->Vitals.Health),HuntToken);
            }
        }
        HuntSend-=Dt;
        if(HuntSend<=0){
            HuntSend=.09f;
            HuntData={HuntZone,HuntPhase,DuelTarget.IsValid()?DuelTarget->PatrolModel:-1,WildGroup.count,int(Mate->Vitals->Vitals.Health),int(Mate->Vitals->Vitals.Stamina),HuntToken,HuntHits,Mate->HuntHits};
            for(auto& Ref:HuntBodies){
                auto* B=Ref.Get();if(!B){HuntData.AddZeroed(8);continue;}
                auto P=B->GetActorLocation();
                HuntData.Append({B->PatrolModel,B->Brain.Id,FMath::CeilToInt(B->Brain.Health),int(P.X),int(P.Y),int(P.Z),int(B->GetActorRotation().Yaw),B->Brain.Telegraph?FMath::Max(1,int(B->Brain.Delay*1000)):0});
            }
            Mate->ClientHunt(HuntData);
        }
    }else{
        if(!HuntPhase)return;
        if(HuntPhase==4){if(HuntSent!=4){UE_LOG(LogTemp,Display,TEXT("LAN10 complete guest"));HuntSent=4;}if(Auto)FPlatformMisc::RequestExit(false);return;}
        for(auto& P:HuntBodies)if(P.IsValid()&&P->Brain.Health>0)P->PoseLegs(Dt,0);
        if(HuntPhase==1 && !HuntSent && HuntTime>.45f && DuelTarget.IsValid() && GetDistanceTo(DuelTarget.Get())<400){
            int Token=HuntZone*1000;for(auto& P:HuntBodies){if(!P.IsValid())return;Token+=P->PatrolModel;}
            HuntSent=1;ServerHunt(HuntZone,2,Token);
            UE_LOG(LogTemp,Display,TEXT("LAN10 loaded zone=%d token=%d"),HuntZone,Token);
        }
        if(HuntPhase==3 && HuntSent!=3){
            int Live=0;for(auto& P:HuntBodies)if(P.IsValid()&&P->Brain.Health>0)++Live;
            HuntSent=3;ServerHunt(HuntZone,3,HuntData[6]);
            UE_LOG(LogTemp,Display,TEXT("LAN10 guest zone=%d live=%d hostHits=%d guestHits=%d hp=%d token=%d"),HuntZone,Live,HuntData[7],HuntData[8],int(Vitals->Vitals.Health),HuntData[6]);
        }
    }
    UpdateHeldVisual();UpdateCameraZoom(Dt);FollowCamera->SetFieldOfView(115);
    auto* B=DuelTarget.Get();
    if(B&&Auto){
        auto Aim=(B->PatrolBounds().GetCenter()-GetPawnViewLocation()).Rotation();
        PC->SetControlRotation(Aim);
        if(HuntPhase==2 && GetDistanceTo(B)>193)AddMovementInput((B->GetActorLocation()-GetActorLocation()).GetSafeNormal2D(),.82f);
    }
    if(Auto && HuntPhase==1 && HuntTime>.29f && B && GetDistanceTo(B)<400 && !HuntShot){HuntPhoto(HuntZone,Host,1);HuntShot=1;}
    if(B&&HuntPhase==2&&Vitals->Vitals.Health>0 && HuntSwing<=0 && (Auto||PC->IsInputKeyDown(EKeys::LeftMouseButton))){
        int Id=B->PatrolModel;
        if(Host)HuntInput(HuntZone,1,Id);else ServerHunt(HuntZone,1,Id);
        HuntSwing=.55f;Attack={};float VisualEnergy=100;Attack.Begin(DzCombat::Item::WoodenSword,VisualEnergy);
    }
    float Energy=100;Attack.Step(Dt,DzCombat::Item::WoodenSword,false,false,Energy);
    AnimateTools(Dt);PoseCombat(Dt);TrackWrist();
    if(Auto&&HuntPhase==2&&HuntShot<2&&HuntData.Num()==33&&HuntData[7]&&HuntData[8]){
        HuntPhoto(HuntZone,Host,2);HuntShot=2;
    }
}
