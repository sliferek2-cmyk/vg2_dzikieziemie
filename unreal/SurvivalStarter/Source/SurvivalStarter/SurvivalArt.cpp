#include "SurvivalArt.h"
#include "SurvivalTreeWind.h"
#include "SurvivalSceneryModel.h"
#include "Components/MeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"

/** Returns a persistent editor-imported material, or null if the optional art is absent. */
UMaterialInterface* SurvivalArt::Find(const TCHAR* Name)
{
    // Use the same lookup for the original slots and the riding mask swap.
    static const bool Wind=FParse::Param(FCommandLine::Get(),TEXT("Dolina1000")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("NoTreeIK"));
    if(Wind && (FCString::Strcmp(Name,TEXT("Grass"))==0 || FCString::Strcmp(Name,TEXT("Bark"))==0 || FCString::Strcmp(Name,TEXT("Needles"))==0 ||
                FCString::Strcmp(Name,TEXT("RideBark"))==0 || FCString::Strcmp(Name,TEXT("RideNeedles"))==0)){
        const FString Variant=FString::Printf(TEXT("/Game/SurvivalArt/TreeWind/M_%s.M_%s"),Name,Name);
        if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,*Variant,nullptr,LOAD_NoWarn)) return Mat;
    }
    const FString Asset=FString::Printf(TEXT("/Game/SurvivalArt/Materials/M_%s.M_%s"),Name,Name);
    return LoadObject<UMaterialInterface>(nullptr,*Asset,nullptr,LOAD_NoWarn);
}

/** Applies a material only after successful resolution; fallback material remains untouched. */
bool SurvivalArt::Apply(UMeshComponent& Mesh,const TCHAR* Name,int32 Index)
{
    if(Index<0 || Index>=Mesh.GetNumMaterials()) return false;
    if(auto* Material=Find(Name)) {Mesh.SetMaterial(Index,Material); return true;}
    return false;
}


/** Resolve only a model from the dedicated static equipment namespace. */
UStaticMesh* SurvivalArt::FindEquipment(SurvivalInventory::Item Type)
{
    const auto Def=SurvivalEquipmentVisual::Definition(Type);
    if(!Def.Mesh) return nullptr;
    if(Type==SurvivalInventory::Item::HuntingBow)
        if(auto* Bow=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SurvivalArt/EquipmentLibrary/Lesnik/SM_HuntingBow_F4.SM_HuntingBow_F4"),nullptr,LOAD_NoWarn)) return Bow;
    const FString Name=UTF8_TO_TCHAR(Def.Mesh);
    // Prefer the item-specific mesh and retain the original catalogue as fallback.
    const FString VariantName=UTF8_TO_TCHAR(SurvivalEquipmentVisual::ForgeName(Type));
    const FString ForgePath=FString::Printf(TEXT("/Game/SurvivalArt/EquipmentLibrary/SM_%s_F3.SM_%s_F3"),*VariantName,*VariantName);
    if(auto* ForgedMesh=LoadObject<UStaticMesh>(nullptr,*ForgePath,nullptr,LOAD_NoWarn)) return ForgedMesh;
    // Prefer detailed tools on upgraded projects, preserving the original as fallback.
    for(const TCHAR* Variant : {TEXT("StoneAxe"),TEXT("StonePickaxe"),TEXT("StoneHammer"),TEXT("WoodenShovel"),
        TEXT("WoodenHoe"),TEXT("StoneMace"),TEXT("Torch"),TEXT("WoodenStaff")}) {
        if(Name!=Variant) continue;
        const FString Detail=FString::Printf(TEXT("/Game/SurvivalArt/EquipmentLibrary/SM_%s_D2.SM_%s_D2"),*Name,*Name);
        if(auto* Detailed=LoadObject<UStaticMesh>(nullptr,*Detail,nullptr,LOAD_NoWarn)) return Detailed;
    }
    const FString Asset=FString::Printf(TEXT("/Game/SurvivalArt/EquipmentLibrary/SM_%s.SM_%s"),*Name,*Name);
    return LoadObject<UStaticMesh>(nullptr,*Asset,nullptr,LOAD_NoWarn);
}

/** Centers a static model at the requested position and aligns its major axis vertically. */
bool SurvivalArt::ApplyEquipment(UStaticMeshComponent& Component,SurvivalInventory::Item Type,const FVector& Center,const FRotator& Pose,double SizeFactor,bool bHeld)
{
    auto* Mesh=FindEquipment(Type);
    if(!Mesh) return false;
    const auto Def=SurvivalEquipmentVisual::Definition(Type);
    const auto Bounds=Mesh->GetBounds();
    const auto E=Bounds.BoxExtent;
    const auto View=SurvivalEquipmentVisual::HeldPose(Type);
    const double Scale=SurvivalEquipmentVisual::Scale(E.GetMax(),bHeld?View.Length:Def.Length*SizeFactor);
    if(Scale<=0) return false;
    const int32 Axis=SurvivalEquipmentVisual::LongAxis(E.X,E.Y,E.Z);
    const FVector Long=Axis==0?FVector::ForwardVector:Axis==1?FVector::RightVector:FVector::UpVector;
    // F3 tools have their butt at the origin. Recover the signed shaft and blade axes after import.
    const bool Tool=Type!=SurvivalInventory::Item::WoodenShield;
    const bool Forge=Tool && Mesh->GetName().EndsWith(TEXT("_F3"));
    const FVector Shaft=Forge && Bounds.Origin[Axis]<0.?-Long:Long;
    FQuat Alignment=FQuat::FindBetweenNormals(Shaft,FVector::UpVector);
    FVector Dimensions(Scale);
    if(!Tool) {
        // The boss extends farther than the grip. Align the thin axis toward the viewer.
        const int32 Thin=E.X<E.Y && E.X<E.Z?0:E.Y<E.Z?1:2;
        FVector Normal=FVector::ZeroVector;
        Normal[Thin]=Bounds.Origin[Thin]<0.?-1.:1.;
        Alignment=FQuat::FindBetweenNormals(Normal,bHeld?-FVector::ForwardVector:FVector::ForwardVector);
    }
    if(Forge && Axis!=0) {
        const double Sign=Type==SurvivalInventory::Item::StoneAxe && Bounds.Origin.X<0.?-1.:1.;
        const FVector Edge=Alignment.RotateVector(FVector::ForwardVector*Sign);
        Alignment=FQuat(FVector::UpVector,-FMath::Atan2(Edge.Y,Edge.X))*Alignment;
        if(bHeld) Dimensions.X*=View.Width;
    }
    // After import alignment the bow runs along local Z. Turn the stave
    // around its grip, keeping the fist upright and catalogue views intact.
    const bool TurnBow=bHeld && Type==SurvivalInventory::Item::HuntingBow;
    if(TurnBow) Alignment=FQuat(FVector::UpVector,PI)*Alignment;
    const FQuat Rotation=Pose.Quaternion()*Alignment;
    Component.SetStaticMesh(Mesh);
    Component.EmptyOverrideMaterials();
    Component.SetRelativeScale3D(Dimensions);
    Component.SetRelativeRotation(Rotation);
    FVector MeshCenter=Center;
    if(TurnBow){
        const auto Grip=SurvivalEquipmentVisual::GripFor(Type);
        MeshCenter+=Pose.Quaternion().RotateVector(FVector(2.*Grip.X,0,0));
    }
    Component.SetRelativeLocation(MeshCenter-Rotation.RotateVector(Bounds.Origin*Dimensions));
    if(Mesh->GetName()==TEXT("SM_HuntingBow_F4")){
        if(bHeld) Component.SetRelativeLocation(Center+Pose.Quaternion().RotateVector(FVector(-6,0,0)));
        return true;
    }
    const auto Names=Component.GetMaterialSlotNames();
    if(Def.Surface) for(int32 I=0;I<Component.GetNumMaterials();++I) {
        const FString Slot=Names.IsValidIndex(I)?Names[I].ToString():FString();
        const TCHAR* Selected=nullptr;
        for(const TCHAR* Candidate:{TEXT("Ashwood"),TEXT("Cord"),TEXT("Hide"),TEXT("Flint"),TEXT("Forged"),TEXT("Honed"),TEXT("Brass"),TEXT("Timber"),TEXT("Stone"),TEXT("Steel"),TEXT("Cloth"),TEXT("Leather")})
            if(Slot.Contains(Candidate)) {Selected=Candidate;break;}
        if(Selected) Apply(Component,Selected,I);
        else Apply(Component,UTF8_TO_TCHAR(Def.Surface),I);
    }
    return true;
}

/** Keep the existing primitive intact when the optional import is missing. */
bool SurvivalArt::ApplyGlade(UStaticMeshComponent& Mesh,const TCHAR* Name,const TCHAR* Surface)
{
    const FString Path=FString::Printf(TEXT("/Game/SurvivalArt/EquipmentLibrary/SM_%s.SM_%s"),Name,Name);
    // Keep the original OBJ as a fallback for projects without the new surfaces.
    UStaticMesh* Asset=nullptr;
    if(FCString::Strcmp(Name,TEXT("GladePine"))==0 && Find(TEXT("Needles"))){
        Asset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SurvivalArt/EquipmentLibrary/SM_GladePine82.SM_GladePine82"),nullptr,LOAD_NoWarn);
    }
    if(!Asset) Asset=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
    if(!Asset) return false;
    Mesh.SetStaticMesh(Asset);
    Mesh.EmptyOverrideMaterials();
    const auto Slots=Mesh.GetMaterialSlotNames();
    for(int32 I=0;I<Mesh.GetNumMaterials();++I) {
        const TCHAR* Selected=Surface;
        if(Slots.IsValidIndex(I)) {
            const FString Slot=Slots[I].ToString();
            for(const TCHAR* Candidate : {TEXT("Timber"),TEXT("Bark"),TEXT("Leaves"),TEXT("Needles")})
                if(Slot.Contains(Candidate)) Selected=Candidate;
        }
        Apply(Mesh,Selected,I);
    }
    return true;
}

/** All glade models share an exporter. Use the tall pine as a reference even for flat rocks. */
FQuat SurvivalArt::GladeRotation()
{
    const UStaticMesh* Pine=LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/SurvivalArt/EquipmentLibrary/SM_GladePine.SM_GladePine"),nullptr,LOAD_NoWarn);
    if(!Pine) return FQuat::Identity;
    const auto Bounds=Pine->GetBounds();
    const auto C=Bounds.Origin;
    const auto H=Bounds.BoxExtent;
    const auto Up=SurvivalScenery::PineUp({C.X,C.Y,C.Z},{H.X,H.Y,H.Z});
    return FQuat::FindBetweenNormals(FVector(Up.X,Up.Y,Up.Z),FVector::UpVector);
}

/** Optional art is loaded on selection only. Both parts must exist before either is shown. */
bool SurvivalArt::FitGrip(UStaticMeshComponent& Hand,UStaticMeshComponent& Sleeve,const UStaticMeshComponent& Tool,SurvivalInventory::Item Type)
{
    const auto Offset=SurvivalEquipmentVisual::GripFor(Type);
    if(!Offset.Visible || !Tool.GetStaticMesh() || (!Tool.GetStaticMesh()->GetName().EndsWith(TEXT("_F3")) && Tool.GetStaticMesh()->GetName()!=TEXT("SM_HuntingBow_F4"))) return false;
    if(!ApplyGlade(Hand,TEXT("RightGrip_G1"),TEXT("Hide")) ||
       !ApplyGlade(Sleeve,TEXT("GripSleeve_G1"),TEXT("Hide"))) return false;
    const auto Names=Sleeve.GetMaterialSlotNames();
    for(int32 I=0;I<Names.Num();++I) {
        const FString Name=Names[I].ToString();
        Apply(Sleeve,Name.Contains(TEXT("Cord"))?TEXT("Cord"):Name.Contains(TEXT("Cloth"))?TEXT("Cloth"):TEXT("Hide"),I);
    }
    const auto P=SurvivalEquipmentVisual::HeldPose(Type);
    const FQuat Rotation=FRotator(P.Pitch,P.Yaw,P.Roll).Quaternion();
    const FVector Centre(P.X,P.Y,P.Z);
    const auto Bounds=Hand.GetStaticMesh()->GetBounds();
    // The asymmetric palm extends toward -X, +Y and -Z. Undo mirrored OBJ axes.
    const FVector Sign(Bounds.Origin.X>0.?-1.:1.,Bounds.Origin.Y<0.?-1.:1.,Bounds.Origin.Z>0.?-1.:1.);
    const double Unit=7.594765/FMath::Max(double(Bounds.BoxExtent.X),.001);
    Hand.SetRelativeTransform(FTransform(Rotation,Centre+Rotation.RotateVector(FVector(Offset.X,0,Offset.Z)),Sign*Unit));
    return true;
}
