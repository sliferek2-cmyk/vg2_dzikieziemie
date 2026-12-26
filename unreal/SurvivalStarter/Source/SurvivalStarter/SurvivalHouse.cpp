#include "SurvivalCharacter.h"
#include "Misc/Paths.h"
#include "HousePlan.h"
#include "SurvivalBuildActor.h"
#include "SurvivalInventoryComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"

/** A furnished starter property, isolated from the default valley and its checkpoints. */
void ASurvivalCharacter::CreateHouse(){
    if(!GetWorld() || GetNetMode()!=NM_Standalone) return;
    const auto Site=GetActorLocation()+FVector(1400,0,0);
    FHitResult Ground;
    if(!GetWorld()->LineTraceSingleByChannel(Ground,Site+FVector(0,0,250),Site-FVector(0,0,500),ECC_Visibility)) return;
    HouseOrigin=FVector(FMath::RoundToDouble(Site.X),FMath::RoundToDouble(Site.Y),FMath::RoundToDouble(Ground.ImpactPoint.Z));
    FActorSpawnParameters Opt;Opt.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const auto Plan=House50::Plan();
    TArray<ASurvivalBuildActor*> Spawned;
    for(const auto& P:Plan){
        const auto Def=SurvivalBuild::Definition(P.Type);
        const auto Center=HouseOrigin+FVector(P.X,P.Y,P.Base+Def.Height*.5);
        auto* A=GetWorld()->SpawnActor<ASurvivalBuildActor>(ASurvivalBuildActor::StaticClass(),Center,FRotator(0,P.Yaw,0),Opt);
        if(!A){for(auto* Other:Spawned) Other->Destroy();return;}
        Spawned.Add(A);A->SetPiece(P.Type,P.Finish);A->DressHouse(P.Profile);A->MarkPaid();
    }
    Inventory->SetNotice(TEXT("Dom w dolinie    /    50 m²     E   Drzwi i świece     B   Budowa"));
}

/** Exercise a fresh property and a separate process reloading its F5 save. */
void ASurvivalCharacter::HouseCheck(){
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted) return;
    const bool Load=FParse::Param(FCommandLine::Get(),TEXT("HouseLoad"));
    const int T=++RideTestFrame;
    const auto Press=[&](FKey Key){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    };
    if(T==6) Press(Load?EKeys::F6:EKeys::Enter);
    if(bStartingStyle){if(T==30) UE_LOG(LogTemp,Error,TEXT("HouseQA startup failed"));return;}
    auto Pose=[&](double X,double Y,double Z,double Pitch,double Yaw){
        GetCharacterMovement()->StopMovementImmediately();
        SetActorLocation(HouseOrigin+FVector(X,Y,Z),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(Pitch,Yaw,0));
    };
    if(T==9){
        Press(EKeys::Zero);
        int N=0,Windows=0,Doors=0,Lights=0,Half=0;double Area=0,Cover=0;
        for(TActorIterator<ASurvivalBuildActor> It(GetWorld());It;++It) if(It->IsPlayerBuilt()){
            ++N;const auto K=It->GetPiece();
            const auto Width=It->GetActorScale3D().X;
            if(K==SurvivalBuild::Piece::Floor){Area+=Width*It->GetActorScale3D().Y;if(Width<1.5) ++Half;}
            if(K==SurvivalBuild::Piece::Roof) Cover+=Width*It->GetActorScale3D().Y;
            if(K==SurvivalBuild::Piece::Window) ++Windows;
            if(SurvivalBuild::Doorway(K)) ++Doors;
            if(It->IsLit()) ++Lights;
        }
        UE_LOG(LogTemp,Display,TEXT("HouseQA restore=%d count=%d area=%.2f cover=%.2f half=%d windows=%d doors=%d lit=%d"),Load,N,Area,Cover,Half,Windows,Doors,Lights);
    }
    if(T==14) Pose(-789,-298,96,3,21);
    if(T==33) Pose(-360,0,96,0,0);
    if(T==39 && !Load) Press(EKeys::F5);
    if(T==48 || T==57){
        FHitResult Hit;FCollisionQueryParams Query(SCENE_QUERY_STAT(HouseDoor),false,this);
        auto Blocked=[&](double Y,double Z){return GetWorld()->LineTraceSingleByChannel(Hit,HouseOrigin+FVector(-320,Y,Z),HouseOrigin+FVector(-180,Y,Z),ECC_Visibility,Query);};
        const bool Door=Blocked(0,120), Glass=Blocked(176,132), Sill=Blocked(176,73);
        UE_LOG(LogTemp,Display,TEXT("HouseQA t=%d closed=%d windowBlocked=%d sill=%d"),T,Door,Glass,Sill);
    }
    if(T==50) Press(EKeys::E);
    if(T>58 && T<=83) AddMovementInput(FVector::ForwardVector,1.);
    if(T==90){
        const auto D=GetActorLocation()-HouseOrigin;
        UE_LOG(LogTemp,Display,TEXT("HouseQA walk X=%.1f Y=%.1f Z=%.1f"),D.X,D.Y,D.Z);
    }
    if(T==96) Pose(-129,12,115,-12,-67);
    if(T==120) Pose(-155,-34,115,-8,61);
    if(T==145) Pose(-95,-353,115,-11,68);
    if(T==169) Pose(-801,701,96,3,-41);
    if(T==199) Pose(-775,0,96,3,0);
    if(T==223) Pose(-167,-228,115,-15,-9);
    if(T==247) Pose(157,50,115,-7,127);
    if(T==29 || T==46 || T==57 || T==91 || T==116 || T==140 || T==163 || T==193 || T==217 || T==242 || T==263)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("house%d_%d.png"),Load?1:0,T),false,false);
}

#include "SurvivalHarvestActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
/** Follow a single tree from the standing trunk to debris through real axe input. */
void ASurvivalCharacter::TreeCheck(){
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Inventory || !bStyleStarted) return;
    if(bStartingStyle){EnterWorld();return;}
    const int T=++RideTestFrame;
    ASurvivalHarvestActor* Node=nullptr;
    for(TActorIterator<ASurvivalHarvestActor> It(GetWorld());It;++It) if(!It->bRock && (!Node || It->GetActorLocation().X<Node->GetActorLocation().X)) Node=*It;
    if(!Node) return;
    const auto Press=[&](FKey Key){
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
    };
    const auto Move=[&](double X,double Y,double Pitch,double Yaw){
        SetActorLocation(Node->GetActorLocation()+FVector(X,Y,96),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(Pitch,Yaw,0));
    };
    if(T==8){TargetCameraDistance=180;Move(-102,0,-13,0);Press(EKeys::Zero);}
    if(T==30) Press(EKeys::Five);
    if(T==36 || T==56 || T==76 || T==165 || T==185 || T==205) Press(EKeys::LeftMouseButton);
    if(T==91) Move(-75,112,-23,-43);
    if(T==136) Move(-70,0,-44,0);
    if(T==226) Press(EKeys::E);
    if(T==231){Move(-45,64,-50,-54);Press(EKeys::Zero);}
    if(T==27 || T==53 || T==117 || T==132 || T==155 || T==215 || T==255){
        UE_LOG(LogTemp,Display,TEXT("TimberQA t=%d phase=%d remaining=%d loot=%d wood=%d bark=%d branches=%d stump=%d material=%s"),T,int(Node->Model.GetPhase()),Node->Model.GetRemaining(),Node->Model.GetLoot(),
            Inventory->CountItem(ESurvivalItem::Wood),Inventory->CountItem(ESurvivalItem::Bark),Inventory->CountItem(ESurvivalItem::Branch),Node->Stump->IsVisible(),*GetNameSafe(Node->Trunk->GetMaterial(0)));
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("pine%d.png"),T),false,false);
    }
}
