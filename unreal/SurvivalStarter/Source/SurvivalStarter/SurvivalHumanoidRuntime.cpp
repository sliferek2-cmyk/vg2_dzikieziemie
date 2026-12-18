#include "SurvivalHumanoidRuntime.h"
#include "SurvivalArt.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UObjectGlobals.h"

namespace SurvivalHumanoid {
    /** Accept only an imported asset in the project's versioned humanoid namespace. */
    static bool AssetPath(const TSharedPtr<FJsonObject>& Object,const FString& Key,FString& Path) {
        return Object.IsValid() && Object->TryGetStringField(Key,Path) &&
            Path.StartsWith(TEXT("/Game/SurvivalArt/Humanoids/V_")) && !Path.Contains(TEXT(".."));
    }

    /** Controllers retain the original procedural preview; this applies only to the optional rig. */
    void ApplyProfile(USkeletalMeshComponent& Visual,const SurvivalAvatar::Profile& Profile,double CapsuleHalfHeight) {
        using namespace SurvivalAvatar;
        const struct {Field Id;const TCHAR* Name;} Fields[]={
            {Build,TEXT("build")},{Shoulders,TEXT("shoulders")},{Waist,TEXT("waist")},
            {Jaw,TEXT("jaw")},{Face,TEXT("face")},{Nose,TEXT("nose")},
            {Proportion,TEXT("proportion")},{Chest,TEXT("chest")},{Bust,TEXT("bust")},
            {Cheeks,TEXT("cheeks")},{Thigh,TEXT("thigh")},{Calf,TEXT("calf")}};
        for(const auto& Field:Fields) {
            const float V=FMath::Clamp((Profile.Value[Field.Id]-4)/4.f,-1.f,1.f);
            Visual.SetMorphTarget(FName(*(FString(Field.Name)+TEXT("_min"))),FMath::Max(-V,0.f));
            Visual.SetMorphTarget(FName(*(FString(Field.Name)+TEXT("_max"))),FMath::Max(V,0.f));
        }
        const double NativeHeight=Profile.Value[Body]?174.813:160.542;
        Visual.SetRelativeScale3D(FVector(Profile.Cm()/NativeHeight));
        Visual.SetRelativeLocation(FVector(0,0,-CapsuleHalfHeight));
    }

    /** Validate all references before changing the displayed body or clip map. */
    bool Load(USkeletalMeshComponent& Visual,TMap<FName,TObjectPtr<UAnimSequence>>& Clips,
              const SurvivalAvatar::Profile& Profile,double CapsuleHalfHeight,FString& Reason) {
        FString Text;
        if(!FFileHelper::LoadFileToString(Text,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("HumanoidImport.json")))) {
            Reason=TEXT("Rig not imported: run PrepareHumanoids with ImportToUnreal first.");return false;
        }
        TSharedPtr<FJsonObject> Root;
        const TSharedRef<TJsonReader<>> Reader=TJsonReaderFactory<>::Create(Text);
        if(!FJsonSerializer::Deserialize(Reader,Root) || !Root.IsValid() || !Root->HasTypedField<EJson::Object>(TEXT("assets"))) {
            Reason=TEXT("Invalid humanoid import report.");return false;
        }
        const auto Assets=Root->GetObjectField(TEXT("assets"));
        const FString Sex=Profile.Value[SurvivalAvatar::Body]?TEXT("male"):TEXT("female");
        if(!Assets.IsValid() || !Assets->HasTypedField<EJson::Object>(Sex)) {
            Reason=TEXT("Selected body missing from humanoid import report.");return false;
        }
        const auto Body=Assets->GetObjectField(Sex);
        FString Path;
        if(!AssetPath(Body,TEXT("mesh"),Path) || !Body->HasTypedField<EJson::Object>(TEXT("clips"))) {
            Reason=TEXT("Incomplete humanoid import report.");return false;
        }
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!Mesh || !Mesh->GetSkeleton()) {Reason=TEXT("Imported skeletal mesh not available.");return false;}
        const auto Paths=Body->GetObjectField(TEXT("clips"));
        TMap<FName,TObjectPtr<UAnimSequence>> Loaded;
        for(int32 I=0;I<static_cast<int32>(Clip::Count);++I) {
            // The procedural gait has no dependency on baked movement sequences.
            const Clip Channel = static_cast<Clip>(I);
            if (Channel==Clip::Walk || Channel==Clip::Run || Channel==Clip::Sprint || Channel==Clip::CrouchWalk) continue;
            const FString Key=UTF8_TO_TCHAR(Info(static_cast<Clip>(I)).Name);
            if(!AssetPath(Paths,Key,Path)) {Reason=TEXT("Missing animation: ")+Key;return false;}
            auto* Anim=LoadObject<UAnimSequence>(nullptr,*Path,nullptr,LOAD_NoWarn);
            if(!Anim || Anim->GetSkeleton()!=Mesh->GetSkeleton()) {
                Reason=TEXT("Animation/skeleton mismatch: ")+Key;return false;
            }
            Loaded.Add(FName(*Key),Anim);
        }
        Visual.SetSkeletalMeshAsset(Mesh);
        Clips=MoveTemp(Loaded);
        ApplyProfile(Visual,Profile,CapsuleHalfHeight);
        return true;
    }

    /** Use the authored F3 butt-of-handle geometry as the grip reference.
        FBX grip-bone axes still need the Windows Persona/PIE visual verification. */
    bool AttachTool(UStaticMeshComponent& Tool,USkeletalMeshComponent& Visual,SurvivalInventory::Item Item) {
        Tool.SetVisibility(false);
        if(Item==SurvivalInventory::Item::None || Item==SurvivalInventory::Item::Food ||
           Item==SurvivalInventory::Item::Water || Item==SurvivalInventory::Item::WoodenShield) return false;
        const FName Socket=Item==SurvivalInventory::Item::HuntingBow?FName(TEXT("grip_l")):FName(TEXT("grip_r"));
        if(!Visual.DoesSocketExist(Socket)) return false;
        Tool.AttachToComponent(&Visual,FAttachmentTransformRules::SnapToTargetNotIncludingScale,Socket);
        const FRotator Pose=FQuat::FindBetweenNormals(FVector::UpVector,FVector::ForwardVector).Rotator();
        if(!SurvivalArt::ApplyEquipment(Tool,Item,FVector::ZeroVector,Pose,1.,false))return false;
        const auto* Mesh=Tool.GetStaticMesh();
        if(!Mesh || !Mesh->GetName().EndsWith(TEXT("_F3")))return false;
        const auto Bounds=Mesh->GetBounds();
        const FVector E=Bounds.BoxExtent;
        const int32 Axis=E.X>E.Y && E.X>E.Z?0:E.Y>E.Z?1:2;
        FVector Shaft=FVector::ZeroVector;Shaft[Axis]=Bounds.Origin[Axis]<0.?-1.:1.;
        using I=SurvivalInventory::Item;
        const double Fraction=Item==I::StoneAxe?.26:Item==I::StonePickaxe?.24:
            Item==I::WoodenShovel || Item==I::WoodenHoe?.30:Item==I::HuntingBow?.50:.12;
        const FVector Point=Shaft*(2.*E[Axis]*Fraction);
        Tool.SetRelativeLocation(-Tool.GetRelativeRotation().Quaternion().RotateVector(Point*Tool.GetRelativeScale3D()));
        Tool.SetVisibility(true);
        return true;
    }
}
