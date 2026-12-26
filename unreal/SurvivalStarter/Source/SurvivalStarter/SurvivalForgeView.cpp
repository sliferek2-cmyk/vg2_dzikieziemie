#include "SurvivalForgeView.h"
#include "SurvivalForgeModel.h"
#include "SurvivalArt.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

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
void Weapon(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,FVector Offset,double Scale){
    if(SurvivalInventory::LocalWeapon(Gear))RenderGear(Surface,Section,weapon(SurvivalInventory::Grade(Gear)),Offset,Scale);
    else if(Section<Surface.GetNumSections())Surface.ClearMeshSection(Section);
}
void Armour(UProceduralMeshComponent& Surface,int Section,SurvivalInventory::Item Gear,const SurvivalAvatar::Profile& Style){
    if(SurvivalInventory::LocalMail(Gear))RenderGear(Surface,Section,armour(SurvivalInventory::Grade(Gear),Style),FVector::ZeroVector,1.);
    else if(Section<Surface.GetNumSections())Surface.ClearMeshSection(Section);
}
}
