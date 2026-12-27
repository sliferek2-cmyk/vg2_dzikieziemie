#include "SurvivalForgeView.h"
#include "SurvivalArcheryModel.h"
#include "SurvivalChain.h"
#include "SurvivalArt.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

#include "SurvivalShields.h"
namespace DzForge {
static void RenderGear(UProceduralMeshComponent& Surface,int Section,const Mesh& Model,FVector Offset,double Scale){
    TArray<FVector> P,N;
    TArray<int32> Indices;
    TArray<FColor> Colors;
    for(const Face& F:Model.faces){
        const auto C=FLinearColor::FromSRGBColor(FColor((F.color>>16)&255,(F.color>>8)&255,F.color&255,255)).ToFColor(false);
        const V Normal=norm(cross(F.b-F.a,F.c-F.a));
        // Mirrored bevels and open cuffs must be visible from either side.
        for(double Sign:{1.,-1.}){
            const int32 I=P.Num();
            for(auto Q:{F.a,F.b,F.c}){
                P.Add(Offset+FVector(Q.x,Q.y,Q.z)*Scale);
                N.Add(FVector(Normal.x,Normal.y,Normal.z)*Sign);
                Colors.Add(C);
            }
            Indices.Add(I);Indices.Add(I+(Sign>0?2:1));Indices.Add(I+(Sign>0?1:2));
        }
    }
    Surface.CreateMeshSection(Section,P,Indices,N,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
    Surface.SetMaterial(Section,SurvivalArt::Find(TEXT("AvatarV1")));
}
void ChainMesh(UProceduralMeshComponent& Surface,double Load,double Hit,double Follow){
    RenderGear(Surface,0,chain(Load,Hit,Follow),FVector::ZeroVector,1.);
}
void Archery(UProceduralMeshComponent& Surface,int Section,int Rank,ArchPart Part){
    if(Rank<0 || Rank>=10)return;
    const auto Shape=Part==ArchPart::Shaft?arrow(Rank):Part==ArchPart::Case?quiver(Rank):bow(Rank,Part==ArchPart::Strung);
    RenderGear(Surface,Section,Shape,FVector::ZeroVector,1.);
}
FVector BowTip(int Rank,bool Upper){
    const auto Tip=nock(Rank,Upper?1.:-1.);
    return FVector(Tip.x,Tip.y,Tip.z);
}
void Weapon(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,FVector Offset,double Scale){
    if(SurvivalInventory::LocalBow(Gear)){
        auto Preview=bow(SurvivalInventory::BowRank(Gear),true);
        for(auto& FaceData:Preview.faces)for(auto* Q:{&FaceData.a,&FaceData.b,&FaceData.c})*Q={Q->y,-Q->x,Q->z};
        RenderGear(Surface,Section,Preview,Offset+FVector(0,0,16),Scale);
    }else if(Gear==SurvivalInventory::Item::WarChain)RenderGear(Surface,Section,chain(0,0,0),Offset,Scale);
    else if(SurvivalInventory::LocalWeapon(Gear))RenderGear(Surface,Section,weapon(SurvivalInventory::Grade(Gear)),Offset,Scale);
    else if(Section<Surface.GetNumSections())Surface.ClearMeshSection(Section);
}
void Shield(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,FVector Offset,double Scale){
    if(SurvivalInventory::LocalShield(Gear))
        RenderGear(Surface,Section,shield(SurvivalInventory::ShieldRank(Gear)),Offset,Scale);
    else if(Section<Surface.GetNumSections())Surface.ClearMeshSection(Section);
}
void Armour(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,const SurvivalAvatar::Profile& Style){
    if(SurvivalInventory::LocalMail(Gear))RenderGear(Surface,Section,armour(SurvivalInventory::Grade(Gear),Style),FVector::ZeroVector,1.);
    else if(Section<Surface.GetNumSections())Surface.ClearMeshSection(Section);
}
}
