#include "SurvivalHarvestActor.h"
#include "EngineUtils.h"
#include "SurvivalCharacter.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalInventoryComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "SurvivalSceneryActor.h"
#include "SurvivalBrood.h"
#include "SurvivalBiomes.h"
#include "SurvivalEcology.h"
#include "SurvivalPatrol100.h"
#include "HAL/IConsoleManager.h"
#include "SurvivalValleyModel.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

/** Opt-in single-player camera pass, using real den spawns and fixed-step wildlife poses. */
void ASurvivalCharacter::BiomeTour(float Dt){
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC || !Valley.IsValid() || !bStyleStarted)return;
    if(bStartingStyle){EnterWorld();return;}
    // Test only. Observe real settling and wake-up, accelerating only the long dormant timer.
    if(FParse::Param(FCommandLine::Get(),TEXT("DZNodeCheck"))){
        using namespace SurvivalHarvest;
        static TWeakObjectPtr<ASurvivalHarvestActor> Targets[2];
        static double Age=0.;
        static bool Valid=true;
        static int Step=0;
        Age+=Dt;
        if(!Step){
            for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It){
                if(FVector::Dist2D(GetActorLocation(),It->GetActorLocation())<2500.)continue;
                Targets[It->bRock?1:0]=*It;
                if(Targets[0].IsValid() && Targets[1].IsValid())break;
            }
        }
        if((Step==1 && Age<1.85)||(Step==2 && Age<2.34)||Step>2)return;
        for(auto& Target:Targets){
            auto* NodePtr=Target.Get();
            if(!NodePtr){Valid=false;continue;}
            if(!Step){
                Valid&=!NodePtr->IsActorTickEnabled() && NodePtr->Model.GetPhase()==SurvivalHarvest::Phase::Standing;
                for(int J=0;J<Hits;++J){
                    bool Did=false;NodePtr->Strike(NodePtr->bRock?Tool::Pickaxe:Tool::Axe,Did);Valid&=Did;
                }
                Valid&=NodePtr->IsActorTickEnabled() && NodePtr->Model.GetPhase()==SurvivalHarvest::Phase::Falling;
            }else if(Step==1){
                Valid&=!NodePtr->IsActorTickEnabled();
                if(!NodePtr->bRock){
                    Valid&=NodePtr->Model.GetPhase()==SurvivalHarvest::Phase::Fallen;
                    for(int J=0;J<Cuts;++J){bool Did=false;NodePtr->Strike(Tool::Axe,Did);Valid&=Did;}
                }
                Valid&=NodePtr->Model.GetPhase()==SurvivalHarvest::Phase::Debris;
                NodePtr->Collect(*Inventory);
                Valid&=NodePtr->IsActorTickEnabled() && !NodePtr->Available();
                NodePtr->Model.Advance(NodePtr->Model.GetTimer()-.12);
            }else Valid&=!NodePtr->IsActorTickEnabled() && NodePtr->Model.GetPhase()==SurvivalHarvest::Phase::Standing;
            UE_LOG(LogTemp,Display,TEXT("DZNodeCheck step=%d rock=%d phase=%d tick=%d valid=%d"),Step,int(NodePtr->bRock),int(NodePtr->Model.GetPhase()),int(NodePtr->IsActorTickEnabled()),int(Valid));
        }
        if(++Step==3){UE_LOG(LogTemp,Display,TEXT("DZNodeCheck complete=%d"),int(Valid));FPlatformMisc::RequestExit(false);}
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("DZScenic"))){
        // Reproducible landscape views. Saving pictures is separate from timed tests.
        const int T=TourTick++,Step=T/42,Rank=Step/2,Frame=T%42;
        if(Rank>=10){if(Frame==4){UE_LOG(LogTemp,Display,TEXT("DZScenic complete"));FPlatformMisc::RequestExit(false);}return;}
        const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Views"));
        if(!TourEye.IsValid()){
            IFileManager::Get().MakeDirectory(*Folder,true);
            TourEye=GetWorld()->SpawnActor<ACameraActor>();
            if(!TourEye.IsValid()){FPlatformMisc::RequestExit(false);return;}
            PC->SetViewTarget(TourEye.Get());
        }
        if(!Frame){
            const auto C=DzHabitat::Centre(DzHabitat::Order[Rank]);
            const bool High=Step%2!=0;
            const double X=C.x-(High?3270.:410.),Y=C.y+(High?2240.:150.);
            const double Height=DzValley::SurfaceZ(X,Y)+(High?1320.:174.);
            const auto Origin=Valley->ValleyOrigin;
            const FVector Eye=Origin+FVector(X,Y,Height);
            const FVector Aim=Origin+FVector(C.x+1420.,C.y+(High?-810.:415.),DzValley::SurfaceZ(C.x+1420.,C.y)+115.);
            TourEye->GetCameraComponent()->SetFieldOfView(High?76.f:83.f);
            TourEye->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
        }
        if(Frame==36){
            const FString Photo=Folder/FString::Printf(TEXT("V%02d_%d.png"),Rank+1,Step%2);
            FScreenshotRequest::RequestScreenshot(Photo,false,false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("DZBestiary100"))){
        constexpr int FramesPer=22;
        int32 First=0,Limit=100,Angle=0;
        FParse::Value(FCommandLine::Get(),TEXT("BestFirst="),First);
        FParse::Value(FCommandLine::Get(),TEXT("BestEnd="),Limit);
        FParse::Value(FCommandLine::Get(),TEXT("BestAngle="),Angle);
        int M=TourTick/FramesPer+FMath::Clamp(First,0,99);
        FString List;
        if(FParse::Value(FCommandLine::Get(),TEXT("BestList="),List)){
            TArray<FString> Requested;
            List.ParseIntoArray(Requested,TEXT("+"),true);
            M=Requested.IsValidIndex(M)?FMath::Clamp(FCString::Atoi(*Requested[M]),0,99):100;
        }
        const int F=TourTick%FramesPer;if(M>=Limit||!FParse::Param(FCommandLine::Get(),TEXT("DZFight100")))++TourTick;
        if(M>=FMath::Min(100,Limit)){
            if(F==7){UE_LOG(LogTemp,Display,TEXT("DZ100 complete end=%d"),M);FPlatformMisc::RequestExit(false);}
            return;
        }
        const int K=DzHabitat::Order[M/10];
        const FString Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("DZ100"));
        if(!TourEye.IsValid()){
            IFileManager::Get().MakeDirectory(*Directory,true);
            Wildlife=MakeShared<DzEco::World>();Wildlife->seedHunts();
            WildActors.SetNum(DzEco::Population+DzEco::Slots);
            TourEye=GetWorld()->SpawnActor<ACameraActor>();
            if(!TourEye.IsValid()){FPlatformMisc::RequestExit(false);return;}
            TourEye->GetCameraComponent()->SetFieldOfView(48.f);
            PC->SetViewTarget(TourEye.Get());
            for(int Zone=0;Zone<10;++Zone){
                int Mask=0,Count=0;
                for(int G=0;G<9;++G){
                    const auto& Den=Wildlife->dens[Wildlife->patrols[Zone][G]];
                    for(int Member=0;Member<Den.count;++Member){
                        const int Id=DzPatrol::Pick(Den.biome,Den.patrol,Member);
                        if(Id<0||Id/10!=DzHabitat::Rank(Zone)){FPlatformMisc::RequestExit(false);return;}
                        Mask|=1<<(Id%10);++Count;
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("DZ100 biome=%d slots=%d mask=%d"),DzHabitat::Rank(Zone)+1,Count,Mask);
            }
            UE_LOG(LogTemp,Display,TEXT("DZ100 AA=%d"),IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"))->GetInt());
        }
        int Picked=INDEX_NONE;
        for(int G=0;G<9 && Picked<0;G++){
            const int D=Wildlife->patrols[K][G];
            for(int Member=0;Member<Wildlife->dens[D].count;++Member)
                if(DzPatrol::Pick(K,G,Member)==M){Picked=D*DzEco::Slots+Member;break;}
        }
        if(Picked<0){FPlatformMisc::RequestExit(false);return;}
        if(FParse::Param(FCommandLine::Get(),TEXT("DZGroup10"))){
            static int T=0,Base=0,Lost=0,Overlap=0,Transfers=0,Threats=0,HitMask=0,Strikes=0,Shots=0;
            static TWeakObjectPtr<ASurvivalBrood> Party[3];
            static const bool Benchmark=FParse::Param(FCommandLine::Get(),TEXT("DZFrameTest"));
            static TArray<double> Intervals;
            static double LastTick=0.,Elapsed=0.;
            const double Now=FPlatformTime::Seconds();
            if(!T){Intervals.Reset();Elapsed=0.;}
            else {Elapsed+=Dt;if(Benchmark)Intervals.Add(1000.*(Now-LastTick));}
            LastTick=Now;
            const int N=FParse::Param(FCommandLine::Get(),TEXT("DZPairs"))?2:3;
            const int Zone=M/10+1;
            if(!T){
                LeaveWild(false);DuelTarget.Reset();WildGroup={};WildDuel=-1;
                for(auto& P:Party){if(P.IsValid())P->Destroy();P.Reset();}
                Wildlife->seedHunts();
                if(!TourTick){EnableSandbox();Inventory->RequestArsenal();EquipWeapon();}
                Vitals->Vitals.Health=100;Vitals->Vitals.Stamina=100;
                Guarding=false;Attack={};SwordSweep={};SwordChain={};Evasion={};BladeGuard={};ShieldBash={};PushedEnemy.Reset();
                Lost=Overlap=Transfers=Threats=HitMask=Strikes=Shots=0;
                int G=0;while(G<9 && DzHabitat::PackSize(K,G)!=N)++G;
                if(G>=9){FPlatformMisc::RequestExit(false);return;}
                Base=Wildlife->patrols[K][G]*DzEco::Slots;
                auto C=DzHabitat::Centre(K);
                DzEco::Point Hero{float(C.x+Angle*320),float(C.y+Angle*150)};
                GetCharacterMovement()->StopMovementImmediately();
                SetActorLocationAndRotation(WildSite(Hero)+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(FRotator::ZeroRotator);PC->SetViewTarget(this);UpdateHeldVisual();
                for(int J=0;J<N;++J){
                    auto& A=Wildlife->animals[Base+J];
                    A.pos={Hero.x+(J?218.f:134.f),Hero.y+(J==0?0.f:J==1?-174.f:174.f)};
                    auto* P=CreateWildActor(Base+J);
                    if(!P||P->PatrolModel/10!=Zone-1){UE_LOG(LogTemp,Error,TEXT("PackQA spawn failed"));FPlatformMisc::RequestExit(false);return;}
                    P->SetActorRotation(FRotator(0,180,0));Party[J]=P;
                    UE_LOG(LogTemp,Display,TEXT("PackQA zone=%d slot=%d model=%d"),Zone,J,P->PatrolModel);
                }
                EngageWild(Base);
                if(WildGroup.count!=N){UE_LOG(LogTemp,Error,TEXT("PackQA join failed zone=%d count=%d"),Zone,WildGroup.count);FPlatformMisc::RequestExit(false);return;}
            }
            ++T;
            RefreshPack();
            int Prior=WildGroup.count;
            float HP[3]={};float H=Vitals->Vitals.Health;
            int Warnings=0;
            for(int J=0;J<N;++J)if(auto* P=Party[J].Get()){
                HP[J]=P->Brain.Health;
                if(P->Brain.Telegraph && HP[J]>0){Threats|=1<<J;++Warnings;}
            }
            if(Warnings>1)++Overlap;
            BattleLive=true;BattleKeys.Reset();
            if(auto* B=DuelTarget.Get()){
                auto Delta=B->GetActorLocation()-GetActorLocation();
                auto Focus=B->PatrolBounds().GetCenter();
                Focus.Z+=B->PatrolBounds().GetExtent().Z*.22;
                if(T<=5){
                    Focus=FVector::ZeroVector;
                    for(int J=0;J<N;++J)Focus+=Party[J]->PatrolBounds().GetCenter()/double(N);
                    Focus.Z+=24;
                }
                PC->SetControlRotation((Focus-GetPawnViewLocation()).Rotation());
                SetActorRotation(Delta.GetSafeNormal2D().Rotation());
                if(Threats || Elapsed>1.75){
                    if(Delta.Size2D()>116)AddMovementInput(Delta.GetSafeNormal2D(),.82f);
                    if(!ShieldBash.active && Attack.Mode==DzCombat::Phase::Idle){
                        if(B->Prone.exposed()){BattleKeys.Add(EKeys::Down);TryCombat();}
                        else if(B->Prone.remaining<=0 && Delta.Size()<=148){
                            BattleKeys.Add(EKeys::RightMouseButton);BattleKeys.Add(EKeys::W);TryCombat();
                        }else if(Warnings)BattleKeys.Add(EKeys::RightMouseButton);
                    }
                }
            }
            TickDuel(Dt);
            BattleLive=false;BattleKeys.Reset();
            AnimateTools(Dt);PoseCombat(Dt);TrackWrist();DemoTick(Dt);UpdateCameraZoom(Dt);FollowCamera->SetFieldOfView(118.f);
            if(H>Vitals->Vitals.Health)++Strikes;
            int Dead=0;bool Hit=false;
            for(int J=0;J<N;++J){
                if(Wildlife->animals[Base+J].state==DzEco::Mode::Dead)++Dead;
                if(auto* P=Party[J].Get())if(P->Brain.Health<HP[J]){Hit=true;HitMask|=1<<J;}
            }
            if(WildGroup.count<Prior && WildGroup.count>0 && DuelTarget.IsValid() && WildGroup.find(WildDuel)>=0)++Transfers;
            if(WildGroup.count+Dead!=N || (WildGroup.count>0 && (!DuelTarget.IsValid() || WildGroup.find(WildDuel)<0)))++Lost;
            int Snap=0;
            if(T==4)Snap=8;
            else if(!(Shots&1) && T>=6 && (Warnings||ShieldBash.active||T>=24))Snap=1;
            else if(!(Shots&2) && Hit)Snap=2;
            else if(!(Shots&4) && Transfers && WildGroup.count>0 && Warnings)Snap=4;
            if(Snap && !Benchmark){
                Shots|=Snap;
                const auto File=Directory/FString::Printf(TEXT("G%02d_%d_%d.png"),Zone,N,Snap);
                FScreenshotRequest::RequestScreenshot(File,false,false);
            }
            if(!WildGroup.count||Elapsed>=22.5||Vitals->Vitals.Health<=0||Lost){
                if(Benchmark){
                    FString Values;
                    for(double Interval:Intervals)Values+=FString::Printf(TEXT("%.4f,"),Interval);
                    UE_LOG(LogTemp,Display,TEXT("DZFrames zone=%d ms=%s"),Zone,*Values);
                }
                UE_LOG(LogTemp,Display,TEXT("PackQA end zone=%d size=%d dead=%d active=%d transfers=%d lost=%d overlap=%d threats=%d hits=%d incoming=%d hero=%.1f shots=%d frames=%d"),Zone,N,Dead,WildGroup.count,Transfers,Lost,Overlap,Threats,HitMask,Strikes,Vitals->Vitals.Health,Shots,T);
                T=0;TourTick+=FramesPer;
            }
            return;
        }

        if(FParse::Param(FCommandLine::Get(),TEXT("DZFight100"))){
            static int T=0,Hits=0;
            static float Hurt=0;
            static bool Shot=false;
            static TWeakObjectPtr<ASurvivalBrood> Last;
            if(!T){
                if(Last.IsValid())Last->Destroy();
                LeaveWild(false);DuelTarget.Reset();WildGroup={};WildDuel=-1;
                Wildlife->seedHunts();
                if(!TourTick){EnableSandbox();Inventory->RequestArsenal();EquipWeapon();}
                Vitals->Vitals.Health=100;Vitals->Vitals.Stamina=100;
                Guarding=false;Attack={};SwordSweep={};SwordChain={};Evasion={};BladeGuard={};ShieldBash={};
                Hits=0;Hurt=0;Shot=false;
                const auto Place=DzHabitat::Centre(K);
                double Phi=Angle*2.15+.628*(M%10);
                DzEco::Point Spot{float(Place.x+360*FMath::Cos(Phi)),float(Place.y+360*FMath::Sin(Phi))};
                auto& Animal=Wildlife->animals[Picked];
                Animal.pos=Spot;
                auto* B=CreateWildActor(Picked);
                if(!B||B->PatrolModel!=M){UE_LOG(LogTemp,Error,TEXT("F100 spawn failed %d"),M);FPlatformMisc::RequestExit(false);return;}
                Last=B;
                FVector Axis=FRotator(0,Angle*75,0).Vector();
                auto HeroSpot=Spot;HeroSpot.x+=Axis.X*(FParse::Param(FCommandLine::Get(),TEXT("DZBash100"))?120:178);HeroSpot.y+=Axis.Y*(FParse::Param(FCommandLine::Get(),TEXT("DZBash100"))?120:178);
                GetCharacterMovement()->StopMovementImmediately();
                SetActorLocationAndRotation(WildSite(HeroSpot)+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3),(-Axis).Rotation(),false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation((-Axis).Rotation());
                B->SetActorRotation(Axis.Rotation());
                if(!WildGroup.join(*Wildlife,Picked)){UE_LOG(LogTemp,Error,TEXT("F100 join failed %d"),M);FPlatformMisc::RequestExit(false);return;}
                B->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                B->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
                WildDuel=Picked;DuelTarget=B;
                UpdateHeldVisual();
                PC->SetViewTarget(this);
            }
            auto* B=Last.Get();
            if(!B){FPlatformMisc::RequestExit(false);return;}
            ++T;
            auto Delta=B->GetActorLocation()-GetActorLocation();
            auto Focus=B->PatrolBounds().GetCenter();
            Focus.Z+=B->PatrolBounds().GetExtent().Z*.22;
            PC->SetControlRotation((Focus-GetPawnViewLocation()).Rotation());
            SetActorRotation(Delta.GetSafeNormal2D().Rotation());
            const bool BashTest=FParse::Param(FCommandLine::Get(),TEXT("DZBash100"));
            const bool ShieldTest=BashTest||FParse::Param(FCommandLine::Get(),TEXT("DZParry100"));
            if(ShieldTest){BattleLive=true;BattleKeys.Reset();}
            if(Hurt>0 && DuelTarget.IsValid()){
                if(Delta.Size2D()>(BashTest?122.:151.))AddMovementInput(Delta.GetSafeNormal2D(),.55f);
                if(BashTest && B->Prone.remaining>0){
                    if(B->Prone.exposed() && !ShieldBash.active && Attack.Mode==DzCombat::Phase::Idle){
                        BattleKeys.Add(EKeys::Down);TryCombat();
                    }
                }else if(BashTest && Delta.Size()<=148 && !ShieldBash.active && Attack.Mode==DzCombat::Phase::Idle){
                    BattleKeys.Add(EKeys::RightMouseButton);BattleKeys.Add(EKeys::W);TryCombat();
                }else if(ShieldTest && B->Brain.Telegraph){
                    if(B->Brain.Delay<=.18f)BattleKeys.Add(EKeys::RightMouseButton);
                }else if(!BashTest && Attack.Mode==DzCombat::Phase::Idle)TryCombat();
            }
            float H=Vitals->Vitals.Health,E=B->Brain.Health;
            TickDuel(Dt);
            if(ShieldTest){BattleLive=false;BattleKeys.Reset();}
            AnimateTools(Dt);PoseCombat(Dt);TrackWrist();DemoTick(Dt);UpdateCameraZoom(Dt);FollowCamera->SetFieldOfView(112.f);
            Hurt+=FMath::Max(0.f,H-Vitals->Vitals.Health);
            if(E>B->Brain.Health)++Hits;
            if(!Shot && (FParse::Param(FCommandLine::Get(),TEXT("DZReceive"))?H>Vitals->Vitals.Health:E>B->Brain.Health)){
                Shot=true;
                const auto File=Directory/FString::Printf(TEXT("B%02d_%02d.png"),M/10+1,M%10+1);
                FScreenshotRequest::RequestScreenshot(File,false,false);
            }
            if(!DuelTarget.IsValid()||T>=240||Vitals->Vitals.Health<=0){
                bool Good=Hits>0 && Hurt>0 && Shot && B->Brain.Health<=0 && Vitals->Vitals.Health>0 && !WildGroup.count && Wildlife->animals[Picked].state==DzEco::Mode::Dead;
                UE_LOG(LogTemp,Display,TEXT("F100 id=%d ok=%d t=%d hits=%d taken=%.2f hp=%.2f weapon=%d distance=%.1f sight=%d"),M,int(Good),T,Hits,Hurt,B->Brain.Health,int(CombatWeapon()),Delta.Size(),int(MonsterVisible(B)));
                T=0;TourTick+=FramesPer;
            }
            return;
        }

        if(F==0){
            for(auto& Prev:WildActors)if(Prev.IsValid()){Prev->Destroy();Prev.Reset();}
            auto* NewBeast=CreateWildActor(Picked);
            if(!NewBeast||NewBeast->PatrolModel!=M){UE_LOG(LogTemp,Error,TEXT("DZ100 spawn failed %d"),M);FPlatformMisc::RequestExit(false);return;}
            const auto Place=DzHabitat::Centre(K);
            const double Phi=Angle*2.15+.628*(M%10);
            DzEco::Point Spot{float(Place.x+360*FMath::Cos(Phi)),float(Place.y+360*FMath::Sin(Phi))};
            const auto Site=WildSite(Spot)+FVector(0,0,NewBeast->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            NewBeast->SetActorLocationAndRotation(Site,FRotator(0,Angle*75,0));
            const FBox Box=NewBeast->PatrolBounds();
            const auto Focus=Box.GetCenter();
            const double Range=FMath::Max(210.,FMath::Max((Box.Max.Z-Box.Min.Z)*2.54,DzPatrol::Models[M].Width*1.52));
            const auto Eye=Focus+FRotator(0,Angle*75,0).RotateVector(FVector(.76,-.68,Angle==0?.22:.32)*Range*(Angle==0?1.:1.22));
            TourEye->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
        }
        auto* Beast=WildActors[Picked].Get();
        if(!Beast)return;
        Beast->PoseLegs(Dt,F<8?125.f:0.f);
        if(F==18){
            const auto File=Directory/FString::Printf(TEXT("B%02d_%02d.png"),M/10+1,M%10+1);
            UE_LOG(LogTemp,Display,TEXT("DZ100 frame=%d slot=%d name=%s"),M,Picked,Beast->EncounterName());
            FScreenshotRequest::RequestScreenshot(File,false,false);
        }
        return;
    }
    constexpr int32 Warm=32,Frames=80,Span=Warm+Frames;
    const int32 Rank=TourTick/Span;
    const int32 Frame=TourTick%Span-Warm;
    ++TourTick;
    if(Rank>=DzHabitat::Count){
        if(TourTick==DzHabitat::Count*Span+24){
            UE_LOG(LogTemp,Display,TEXT("BiomeTour complete frames=800"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Biomes"));
    if(!TourEye.IsValid()){
        IFileManager::Get().MakeDirectory(*Folder,true);
        Wildlife=MakeShared<DzEco::World>();
        Wildlife->seedHunts();
        WildActors.SetNum(DzEco::Population+DzEco::Slots);
        CreateDens();
        TourEye=GetWorld()->SpawnActor<ACameraActor>();
        if(!TourEye.IsValid()){FPlatformMisc::RequestExit(false);return;}
        TourEye->GetCameraComponent()->SetFieldOfView(67.f);
        PC->SetViewTarget(TourEye.Get());
    }
    const int K=DzHabitat::Order[Rank];
    const int32 Den=Wildlife->patrols[K][4];
    const auto& Pack=Wildlife->dens[Den];
    const int32 Slot=Den*DzEco::Slots;
    if(Frame==-Warm){
        for(auto& Weak:WildActors)if(Weak.IsValid()){Weak->Destroy();Weak.Reset();}
        // Start each observation at dawn with a full naturally seeded patrol.
        Wildlife->seedHunts();
        WildAccumulator=0;
        for(int J=0;J<Pack.count;++J){
            auto* Beast=CreateWildActor(Slot+J);
            if(!Beast){FPlatformMisc::RequestExit(false);return;}
            UE_LOG(LogTemp,Display,TEXT("Hunt rank=%d site=%d species=%d level=%d group=%d"),Rank,K,Beast->Brain.Id,Beast->Brain.Level,Pack.count);
        }
    }
    WildAccumulator+=Dt;
    while(WildAccumulator>=DzEco::Step){
        Wildlife->tick(10.f);
        WildAccumulator-=DzEco::Step;
    }
    FVector Mean=FVector::ZeroVector;
    for(int J=0;J<Pack.count;++J){
        auto* Beast=WildActors[Slot+J].Get();
        if(!Beast)return;
        const auto& A=Wildlife->animals[Slot+J];
        const double Foot=Beast->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const auto Goal=WildSite(A.pos)+FVector(0,0,Foot);
        const auto Facing=FVector(A.heading.x,A.heading.y,0).Rotation();
        Beast->SetActorLocationAndRotation(FMath::VInterpTo(Beast->GetActorLocation(),Goal,Dt,13.f),
            FMath::RInterpTo(Beast->GetActorRotation(),Facing,Dt,10.f));
        Beast->Brain=A.brain;
        Beast->PoseLegs(Dt,A.stride);
        Mean+=Beast->GetActorLocation();
    }
    Mean/=double(Pack.count);
    const double T=FMath::Max(Frame,0)/double(Frames-1);
    const double Ease=T*T*(3.-2.*T);
    const double Range=1100.-Ease*(Pack.count==1?620.:390.);
    const double Pan=-.46+.94*T;
    const auto Eye=Mean+FVector(Range*FMath::Cos(Pan),Range*FMath::Sin(Pan),490.-Ease*386.);
    const auto Focus=Mean+FVector(0,0,94.-Ease*68.);
    TourEye->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
    if(Frame>=0){
        const FString File=Folder/FString::Printf(TEXT("grove%04d.png"),Rank*Frames+Frame);
        FScreenshotRequest::RequestScreenshot(File,false,false);
    }
}
