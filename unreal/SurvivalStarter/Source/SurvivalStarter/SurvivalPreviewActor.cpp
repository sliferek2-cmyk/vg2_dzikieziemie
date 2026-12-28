#include "SurvivalPreviewActor.h"
#include "SurvivalForgeView.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SurvivalArt.h"
#include "ProceduralMeshComponent.h"
#include "SurvivalAvatarView.h"
#include "SurvivalPortrait.h"
#include "SurvivalArmourFinish.h"
#include "SurvivalCharacter.h"
#include "SurvivalInventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

/** Adds a locally rendered, collision-free part of the fallback mannequin. */
UStaticMeshComponent* ASurvivalPreviewActor::Part(FName Name,UStaticMesh* Mesh,const FVector& Location,const FVector& Scale)
{
    auto* C=CreateDefaultSubobject<UStaticMeshComponent>(Name);
    C->SetupAttachment(ModelRoot);
    C->SetStaticMesh(Mesh);
    C->SetRelativeLocation(Location); C->SetRelativeScale3D(Scale);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCastShadow(false); return C;
}

/** Creates an isolated capture and a simple non-nude 3D mannequin. */
ASurvivalPreviewActor::ASurvivalPreviewActor()
{
    SetActorEnableCollision(false);
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("PreviewRoot")); SetRootComponent(Root);
    ModelRoot=CreateDefaultSubobject<USceneComponent>(TEXT("ModelRoot")); ModelRoot->SetupAttachment(Root);
    Avatar=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ClothedAvatar"));
    Avatar->SetupAttachment(ModelRoot);
    Avatar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Avatar->SetCastShadow(false);
    Skeletal=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CurrentCharacterMesh")); Skeletal->SetupAttachment(ModelRoot);
    Skeletal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Body.Add(Part(TEXT("Head"),Sphere.Object,FVector(0,0,162),FVector(.28,.28,.32)));
    Body.Add(Part(TEXT("Torso"),Cube.Object,FVector(0,0,104),FVector(.30,.48,.65)));
    Body.Add(Part(TEXT("LeftArm"),Cube.Object,FVector(0,-33,105),FVector(.20,.15,.57)));
    Body.Add(Part(TEXT("RightArm"),Cube.Object,FVector(0,33,105),FVector(.20,.15,.57)));
    Body.Add(Part(TEXT("LeftLeg"),Cube.Object,FVector(0,-13,36),FVector(.24,.21,.65)));
    Body.Add(Part(TEXT("RightLeg"),Cube.Object,FVector(0,13,36),FVector(.24,.21,.65)));
    // Order matches clothing slot mapping in SetClothes.
    Clothing.Add(Part(TEXT("Cap"),Sphere.Object,FVector(0,0,174),FVector(.34,.34,.14)));
    Clothing.Add(Part(TEXT("Tunic"),Cube.Object,FVector(0,0,105),FVector(.34,.52,.67)));
    Clothing.Add(Part(TEXT("LeftTrouser"),Cube.Object,FVector(0,-13,37),FVector(.27,.24,.64)));
    Clothing.Add(Part(TEXT("RightTrouser"),Cube.Object,FVector(0,13,37),FVector(.27,.24,.64)));
    Clothing.Add(Part(TEXT("LeftBoot"),Cube.Object,FVector(5,-13,10),FVector(.36,.25,.20)));
    Clothing.Add(Part(TEXT("RightBoot"),Cube.Object,FVector(5,13,10),FVector(.36,.25,.20)));
    Clothing.Add(Part(TEXT("LeftGlove"),Cube.Object,FVector(0,-33,78),FVector(.23,.18,.17)));
    Clothing.Add(Part(TEXT("RightGlove"),Cube.Object,FVector(0,33,78),FVector(.23,.18,.17)));
    // Extra preview accessories: cloak, melee, shield, axe, pickaxe and torch.
    Clothing.Add(Part(TEXT("Cloak"),Cube.Object,FVector(-19,0,89),FVector(.055,.54,1.10)));
    Clothing.Add(Part(TEXT("Club"),Cube.Object,FVector(8,43,60),FVector(.10,.10,.65)));
    Clothing.Add(Part(TEXT("Shield"),Sphere.Object,FVector(14,-38,92),FVector(.09,.42,.49)));
    Clothing.Add(Part(TEXT("AxeHandle"),Cube.Object,FVector(-20,-26,82),FVector(.06,.06,.65)));
    Clothing.Add(Part(TEXT("AxeHead"),Cube.Object,FVector(-20,-26,113),FVector(.12,.22,.11)));
    Clothing.Add(Part(TEXT("PickHandle"),Cube.Object,FVector(-20,26,82),FVector(.06,.06,.65)));
    Clothing.Add(Part(TEXT("PickHead"),Cube.Object,FVector(-20,26,113),FVector(.12,.30,.055)));
    Clothing.Add(Part(TEXT("Torch"),Cube.Object,FVector(-19,0,56),FVector(.08,.08,.42)));
    Clothing.Add(Part(TEXT("BackupWeapon"),Cube.Object,FVector(-24,17,60),FVector(.08,.08,.56)));
    Clothing.Add(Part(TEXT("WeaponOneDetailA"),Cube.Object,FVector(8,43,90),FVector(.06,.22,.07)));
    Clothing.Add(Part(TEXT("WeaponOneDetailB"),Cube.Object,FVector(8,43,40),FVector(.06,.22,.07)));
    Clothing.Add(Part(TEXT("WeaponTwoDetailA"),Cube.Object,FVector(-24,17,90),FVector(.06,.22,.07)));
    Clothing.Add(Part(TEXT("WeaponTwoDetailB"),Cube.Object,FVector(-24,17,40),FVector(.06,.22,.07)));
    ImportedEquipment.Add(Part(TEXT("ImportedWeaponOne"),Cube.Object,FVector::ZeroVector,FVector(1)));
    ImportedEquipment.Add(Part(TEXT("ImportedWeaponTwo"),Cube.Object,FVector::ZeroVector,FVector(1)));
    ImportedEquipment.Add(Part(TEXT("ImportedAxe"),Cube.Object,FVector::ZeroVector,FVector(1)));
    ImportedEquipment.Add(Part(TEXT("ImportedPickaxe"),Cube.Object,FVector::ZeroVector,FVector(1)));
    ImportedEquipment.Add(Part(TEXT("ImportedShield"),Cube.Object,FVector::ZeroVector,FVector(1)));
    ImportedEquipment.Add(Part(TEXT("ImportedUtility"),Cube.Object,FVector::ZeroVector,FVector(1)));
    for(auto& C:ImportedEquipment) C->SetVisibility(false);
    for(auto& C:Clothing) C->SetVisibility(false);
    auto* Light=CreateDefaultSubobject<UPointLightComponent>(TEXT("PreviewLight"));
    Light->SetupAttachment(Root); Light->SetRelativeLocation(FVector(160,70,230)); Light->SetIntensity(7500.f); Light->SetAttenuationRadius(600.f);
    auto* Fill=CreateDefaultSubobject<UPointLightComponent>(TEXT("PreviewFill"));
    Fill->SetupAttachment(Root);
    Fill->SetRelativeLocation(FVector(144,-102,108));
    Fill->SetIntensity(4700.f);
    Fill->SetAttenuationRadius(360.f);
    Fill->SetCastShadows(false);
    Light->SetSpecularScale(.045f);
    Fill->SetSpecularScale(.012f);
    Light->SetSourceRadius(18.f);
    Fill->SetSourceRadius(24.f);
    // A broad, diffuse edge light separates dark hair from the backdrop.
    auto* HairLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("PreviewHairLight"));
    HairLight->SetupAttachment(Root);
    HairLight->SetRelativeLocation(FVector(-72,-94,239));
    HairLight->SetAttenuationRadius(236.f);
    HairLight->SetIntensity(3400.f);
    HairLight->SetSourceRadius(42.f);
    HairLight->SetSpecularScale(.028f);
    HairLight->SetCastShadows(false);
    Capture=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PreviewCapture")); Capture->SetupAttachment(Root);
    Capture->SetRelativeLocation(FVector(300,90,110));
    Capture->SetRelativeRotation((FVector(0,0,90)-FVector(300,90,110)).Rotation());
    Capture->FOVAngle=42.f; Capture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
    Capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Capture->bCaptureEveryFrame=false; Capture->bCaptureOnMovement=false;
}

/** Allocate the render target outside editor assets; only inventory owns a preview session. */
void ASurvivalPreviewActor::BeginPlay()
{
    Super::BeginPlay();
    Target=NewObject<UTextureRenderTarget2D>(this);
    Target->ClearColor=FLinearColor(.025f,.045f,.055f,1.f);
    Target->RenderTargetFormat=RTF_RGBA8;
    Target->InitAutoFormat(800,1000);
    Target->UpdateResourceImmediate(true);
    Capture->TextureTarget=Target;
    // A fixed studio background gives the dark trousers and hair a readable silhouette.
    if(auto* Shader=SurvivalArt::Find(TEXT("AvatarV1"))){
        auto* Wall=NewObject<UProceduralMeshComponent>(this);
        Wall->SetupAttachment(Root);
        Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wall->SetCastShadow(false);
        Wall->RegisterComponent();
        TArray<FVector> P,N;
        TArray<FColor> Colors;
        TArray<int32> Indices;
        for(int32 I=0;I<=8;++I){
            const int32 V=I*2;
            const float K=1.f-FMath::Abs(I-4)*.21f;
            for(int32 Side:{-1,1}){
                P.Add(FVector(-108,Side*250,60*I-140));
                N.Add(FVector(1,0,0));
                Colors.Add(FLinearColor(.046f*K,.106f*K,.112f*K).ToFColor(false));
            }
            if(I>0)Indices.Append({V-2,V,V-1,V-1,V,V+1});
        }
        Wall->CreateMeshSection(0,P,Indices,N,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
        Wall->SetMaterial(0,Shader);
    }
    Capture->ShowOnlyActorComponents(this,false);
    for(auto& C:Body) SurvivalArt::Apply(*C,TEXT("Leather"));
    for(int32 I=0;I<Clothing.Num();++I) {
        const TCHAR* Surface=(I<=7 || I==8)?TEXT("Cloth"):TEXT("Timber");
        if(I==4 || I==5 || I==6 || I==7) Surface=TEXT("Leather");
        if(I==12 || I==14) Surface=TEXT("Stone");
        SurvivalArt::Apply(*Clothing[I],Surface);
    }
}

/** Show clothing geometry only for the corresponding occupied slots on the fallback. */
void ASurvivalPreviewActor::SetClothes(const USurvivalInventoryComponent& Inventory,bool bProxy)
{
    const int32 SlotForPart[]={0,1,2,2,3,3,4,4,5,6,7,8,8,9,9,10,11,6,6,11,11};
    for(int32 I=0;I<Clothing.Num();++I)
        Clothing[I]->SetVisibility(bProxy && Inventory.GetWorn(SlotForPart[I])!=ESurvivalItem::None);
    SetWeaponPreview(Inventory,6,9,17,18,bProxy);
    SetWeaponPreview(Inventory,11,16,19,20,bProxy);
    const int32 Slots[]={6,11,8,9,7,10};
    const int32 Hidden[][3]={{9,17,18},{16,19,20},{11,12,-1},{13,14,-1},{10,-1,-1},{15,-1,-1}};
    const FVector Centers[]={FVector(8,43,66),FVector(-24,17,76),FVector(-20,-26,82),FVector(-20,26,82),FVector(14,-38,92),FVector(-22,0,93)};
    for(int32 I=0;I<ImportedEquipment.Num();++I) {
        auto* PartMesh=ImportedEquipment[I].Get();
        PartMesh->SetVisibility(false);
        if(bProxy && SurvivalArt::ApplyEquipment(*PartMesh,static_cast<SurvivalInventory::Item>(Inventory.GetWorn(Slots[I])),Centers[I],FRotator::ZeroRotator,.72)) {
            for(int32 Index:Hidden[I]) if(Index>=0) Clothing[Index]->SetVisibility(false);
            PartMesh->SetVisibility(true);
        }
    }
}

/** Draws distinct schematic silhouettes for the supported weapon types. */
void ASurvivalPreviewActor::SetWeaponPreview(const USurvivalInventoryComponent& Inventory,int32 Slot,int32 Main,int32 DetailA,int32 DetailB,bool bProxy)
{
    const auto Type=Inventory.GetWorn(Slot);
    auto* Shaft=Clothing[Main].Get();
    auto* A=Clothing[DetailA].Get();
    auto* B=Clothing[DetailB].Get();
    FVector Center=Shaft->GetRelativeLocation(); Center.Z=70.f;
    Shaft->SetRelativeLocation(Center);
    Shaft->SetRelativeRotation(FRotator::ZeroRotator);
    Shaft->SetRelativeScale3D(FVector(.10,.10,.65));
    A->SetVisibility(false); B->SetVisibility(false);
    A->SetRelativeRotation(FRotator::ZeroRotator); B->SetRelativeRotation(FRotator::ZeroRotator);
    A->SetRelativeLocation(Center+FVector(0,0,30));
    A->SetRelativeScale3D(FVector(.09,.25,.07));
    B->SetRelativeScale3D(FVector(.06,.14,.12));
    if(!bProxy) return;
    SurvivalArt::Apply(*Shaft,Type==ESurvivalItem::StoneKnife?TEXT("Stone"):TEXT("Timber"));
    SurvivalArt::Apply(*A,Type==ESurvivalItem::StoneSpear || Type==ESurvivalItem::BattleAxe?TEXT("Stone"):TEXT("Timber"));
    SurvivalArt::Apply(*B,TEXT("Timber"));
    switch(Type) {
        case ESurvivalItem::WoodenStaff:Shaft->SetRelativeScale3D(FVector(.065,.065,1.15));break;
        case ESurvivalItem::StoneMace:
            Shaft->SetRelativeScale3D(FVector(.07,.07,.63));A->SetRelativeScale3D(FVector(.20,.20,.20));A->SetVisibility(true);SurvivalArt::Apply(*A,TEXT("Stone"));break;
        case ESurvivalItem::Sling:Shaft->SetRelativeScale3D(FVector(.04,.04,.32));SurvivalArt::Apply(*Shaft,TEXT("Cloth"));break;
        case ESurvivalItem::StoneKnife:Shaft->SetRelativeScale3D(FVector(.045,.065,.30));break;
        case ESurvivalItem::WoodenSword:
            Shaft->SetRelativeScale3D(FVector(.045,.10,.76));
            A->SetRelativeLocation(Center-FVector(0,0,24)); A->SetVisibility(true);break;
        case ESurvivalItem::StoneSpear:
            Shaft->SetRelativeScale3D(FVector(.055,.055,1.10));
            A->SetRelativeLocation(Center+FVector(0,0,55)); A->SetRelativeScale3D(FVector(.065,.14,.18)); A->SetVisibility(true);break;
        case ESurvivalItem::BattleAxe:
            Shaft->SetRelativeScale3D(FVector(.06,.06,.75));
            A->SetRelativeScale3D(FVector(.10,.28,.18)); A->SetVisibility(true);break;
        case ESurvivalItem::HuntingBow:
            Shaft->SetRelativeScale3D(FVector(.055,.055,.64));
            A->SetRelativeLocation(Center+FVector(0,-11,31)); A->SetRelativeRotation(FRotator(0,0,45));
            B->SetRelativeLocation(Center+FVector(0,-11,-31)); B->SetRelativeRotation(FRotator(0,0,-45));
            A->SetRelativeScale3D(FVector(.055,.055,.32)); B->SetRelativeScale3D(FVector(.055,.055,.32));
            A->SetVisibility(true); B->SetVisibility(true);break;
        default: break;
    }
}

/** Refresh all player sections from the live chest slot, removing stale parts after breakage. */
static void FitPlayerKit(UProceduralMeshComponent& Surface,const SurvivalAvatar::Profile& Style,SurvivalInventory::Item Gear)
{
    auto* Finish=ResolveDZFinish(Gear);
    for(int32 Piece=0;Piece<3;++Piece){
        const int32 Section=Piece+1;
        Surface.ClearMeshSection(Section);
        if(!DzKit::Sections::visible(Gear,Piece))continue;
        const auto Cut=DzCuts::make(Gear,Piece,&Style);
        TArray<FVector> P,N;
        TArray<FColor> Colors;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tangents;
        TArray<int32> Faces;
        for(const auto& Sample:Cut.mesh.samples){
            const auto RGB=Finish?DzCuts::modulation(Cut.dye[P.Num()]):Cut.dye[P.Num()];
            UV.Emplace(Sample.u,Sample.v);
            Tangents.Emplace(FVector(Sample.t.X,Sample.t.Y,Sample.t.Z),Sample.sign<0);
            Colors.Emplace(uint8(RGB.X),uint8(RGB.Y),uint8(RGB.Z),255);
            P.Emplace(Sample.p.X,Sample.p.Y,Sample.p.Z);
            N.Emplace(Sample.n.X,Sample.n.Y,Sample.n.Z);
        }
        Faces.Append(Cut.mesh.faces.data(),int32(Cut.mesh.faces.size()));
        Surface.CreateMeshSection(Section,P,Faces,N,UV,Colors,Tangents,false);
        Surface.SetMaterial(Section,Finish?Finish:Surface.GetMaterial(0));
        UE_LOG(LogTemp,Display,TEXT("Fitted player kit item=%d part=%d vertices=%d"),int(Gear),Piece,P.Num());
    }
}

/** Uses the actual pawn skeletal mesh if available, otherwise shows the 3D mannequin. */
void ASurvivalPreviewActor::UpdatePreview(const ASurvivalCharacter& Character,const USurvivalInventoryComponent& Inventory)
{
    auto* Source=Character.GetMesh();
    const bool bProxy=!Source || !Source->GetSkeletalMeshAsset();
    // Both views prefer the same profile. Keep the skeletal mesh as a material fallback.
    auto Style=Character.PreviewStyle();
    for(int32 Slot=0;Slot<6;++Slot) Style.Worn[Slot]=Inventory.GetWorn(Slot)!=ESurvivalItem::None;
    const bool Editing=Character.AvatarRow()>=0;
    if(Editing){Style.Worn[4]=false;Style.Worn[1]=Style.Worn[2]=Style.Worn[3]=true;}
    const bool Custom=Editing?SurvivalAvatar::Rebuild(*Avatar,Style,[&](SurvivalAvatar::Point Q){
        return SurvivalAvatar::Studio::Rest(Q,Style.Cm());
    }):SurvivalAvatar::Rebuild(*Avatar,Style);
    if(!Custom && !bProxy) {
        Skeletal->SetSkeletalMeshAsset(Source->GetSkeletalMeshAsset());
        Skeletal->SetRelativeTransform(Source->GetRelativeTransform());
        Skeletal->AddRelativeLocation(FVector(0,0,90));
        for(int32 I=0;I<Source->GetNumMaterials();++I) Skeletal->SetMaterial(I,Source->GetMaterial(I));
    }
    Avatar->SetVisibility(Custom);
    Skeletal->SetVisibility(!bProxy && !Custom);
    for(auto& C:Body) C->SetVisibility(bProxy && !Custom);
    SetClothes(Inventory,(bProxy || Custom) && Character.AvatarRow()<0);
    if(Custom) {
        const auto ChestGear=Editing?SurvivalInventory::Item::None:static_cast<SurvivalInventory::Item>(Inventory.GetWorn(1));
        FitPlayerKit(*Avatar,Style,ChestGear);
        DzForge::Armour(*Avatar,4,ChestGear,Style);
        const auto GuardItem=Character.AvatarRow()<0?static_cast<SurvivalInventory::Item>(Inventory.GetWorn(7)):SurvivalInventory::Item::None;
        DzForge::Shield(*Avatar,7,GuardItem,FVector(30,-39,98),.76);
        if(SurvivalInventory::LocalShield(GuardItem)){
            Clothing[10]->SetVisibility(false);
            ImportedEquipment[4]->SetVisibility(false);
        }
        for(int32 Side=0;Side<2;++Side){
            const auto Gear=Editing?SurvivalInventory::Item::None:static_cast<SurvivalInventory::Item>(Inventory.GetWorn(Side?11:6));
            DzForge::Weapon(*Avatar,5+Side,Gear,FVector(15,Side?-55.:55.,72),.76);
            if(SurvivalInventory::LocalWeapon(Gear) || SurvivalInventory::LocalBow(Gear) || Gear==SurvivalInventory::Item::WarChain){
                for(int32 Index:{Side?16:9,Side?19:17,Side?20:18})Clothing[Index]->SetVisibility(false);
            }
        }
        for(int32 I=1;I<8;++I) Clothing[I]->SetVisibility(false);
        const double H=Style.Cm();
        Clothing[0]->SetRelativeLocation(FVector(3,0,H*.984));
        Clothing[0]->SetRelativeScale3D(FVector(.29,.26,.15)*(H/175.));
        Clothing[8]->SetRelativeLocation(FVector(-17,0,H*.49));
        Clothing[8]->SetRelativeScale3D(FVector(.055,.54,1.10)*(H/175.));
    }
    const bool Close=Character.FaceView();
    const double Focus=Close?Style.Cm()*.93:(Custom?Style.Cm()*.5:94.);
    Capture->SetRelativeLocation(FVector(Close?91.*Style.Cm()/175.:(Editing?1.90*Style.Cm():340.),0,Focus));
    Capture->SetRelativeRotation(FRotator(0,180,0));
    Capture->FOVAngle=Close?28.f:32.f;
    // The vertex-colour preview uses one glossy material for every surface.
    // Suppress its broad white hotspots in the editor. Eye highlights are authored.
    Capture->ShowFlags.SetDirectionalLights(!Editing);
    Capture->ShowFlags.SetSpecular(!Editing);
    Capture->ShowFlags.SetReflectionEnvironment(!Editing);
    Capture->ShowFlags.SetAtmosphere(false);
    Capture->ShowFlags.SetFog(false);
    if(FParse::Param(FCommandLine::Get(),TEXT("DZKitReview"))){
        Capture->SetRelativeLocation(FVector(166,0,Style.Cm()*.668));
        ModelRoot->SetRelativeRotation(FRotator(0,24,0));
    }
    if(Target) Capture->CaptureScene();
}

/** Rotate only the model and refresh the isolated image. */
void ASurvivalPreviewActor::RotatePreview()
{
    ModelRoot->AddLocalRotation(FRotator(0,45,0));
    if(Target) Capture->CaptureScene();
}

/** Returns the render target owned by this preview session. */
UTextureRenderTarget2D* ASurvivalPreviewActor::GetTexture() const
{
    return Target.Get();
}

void ASurvivalPreviewActor::SetReviewAngle(double Degrees)
{
    ModelRoot->SetRelativeRotation(FRotator(0,Degrees,0));
    if(Target)Capture->CaptureScene();
}
