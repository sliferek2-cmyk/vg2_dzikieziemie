#include "SurvivalCharacter.h"
#include "SurvivalInventoryComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

/** Send stock and survival data to the owning connection only. */
void ASurvivalCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ASurvivalCharacter,NetPack,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ASurvivalCharacter,NetBars,COND_OwnerOnly);
}
/** Serialize from server memory rather than accepting a client snapshot. */
void ASurvivalCharacter::SyncOwner(float Seconds){
    if(!HasAuthority() || GetNetMode()==NM_Standalone || !Inventory || !Vitals) return;
    SyncDelay-=Seconds;
    if(SyncDelay>0.) return;
    SyncDelay=.2;
    NetBars=Vitals->GetVitals();
    DzWorld::Stream Data;
    DzWorld::Codec::Player(Data,Inventory->Model,Inventory->Outfit,Inventory->Story,Appearance);
    if(!Data.Good) return;
    NetPack.Reset();
    for(int Value:Data.Words) NetPack.Add(Value);
}
/** Keep appearance local while replacing inventory, equipment and quest data together. */
void ASurvivalCharacter::OnRepPack(){
    if(!Inventory) return;
    DzWorld::Stream Data;
    for(int32 Value:NetPack) Data.Words.push_back(Value);
    Data.Reading=true;
    DzWorld::Snapshot Saved;
    DzWorld::Codec::Player(Data,Saved.Pack,Saved.Gear,Saved.Story,Saved.Look);
    if(!Data.Good || Data.Offset!=Data.Words.size()) return;
    Inventory->Model=Saved.Pack;Inventory->Story=Saved.Story;Inventory->Outfit=Saved.Gear;
    if(bInventoryOpen) RefreshPreview();
}
/** Apply the server survival values after replication. */
void ASurvivalCharacter::OnRepBars(){if(Vitals) Vitals->Vitals=NetBars;}
/** Avoid local mutation for remote commands. */
bool ASurvivalCharacter::ForwardIntent(DzWorld::Intent Op,int32 A,int32 B){
    if(HasAuthority()) return false;
    if(IsLocallyControlled() && StyleRow<0 && DzWorld::Allowed(Op,A,B)) ServerIntent(static_cast<int32>(Op),A,B);
    return true;
}
/** Reuse the authority's original reach, knowledge, collision, capacity and payment rules. */
void ASurvivalCharacter::ServerIntent_Implementation(int32 Code,int32 A,int32 B){
    using DzWorld::Intent;
    const auto Op=static_cast<Intent>(Code);
    if(!Inventory || !Vitals || Vitals->GetVitals().Health<=0 || !DzWorld::Allowed(Op,A,B)) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now<NextIntent) return;
    NextIntent=Now+.04;
    switch(Op){
        case Intent::Use:
            if(B && SurvivalEquipment::EquipmentSlot(Inventory->GetSlot(A).Type)!=SurvivalEquipment::Slot::Count) Inventory->Equip(A);
            else Inventory->UseItem(A,Vitals);
            break;
        case Intent::Equip:Inventory->EquipTo(A,B);break;
        case Intent::Remove:Inventory->Unequip(A);break;
        case Intent::Move:Inventory->MoveItem(A,B);break;
        case Intent::Split:Inventory->SplitItem(A);break;
        case Intent::Merge:Inventory->MergeBackpack();break;
        case Intent::Drop:SelectedSlot=A;DropSelected(B!=0);break;
        case Intent::Learn:Inventory->LearnRecipe(A);break;
        case Intent::Craft:Inventory->Craft(A,B);break;
        case Intent::Interact:Interact();break;
        case Intent::Swing:EquippedTool=static_cast<SurvivalHarvest::Tool>(A);SwingTool();break;
        case Intent::Build:BuildPiece=static_cast<SurvivalBuild::Piece>(A);BuildQuarter=B;PlaceBuild();break;
        case Intent::Demolish:bBuildMode=true;DemolishBuild();bBuildMode=false;break;
    }
}
