#include "SurvivalAvatarView.h"
#include "SurvivalArt.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace SurvivalAvatar {
#include "SurvivalAvatarFemale.inl"
#include "SurvivalAvatarMale.inl"

    /** Convert the selected sRGB swatch to the linear bytes read by the UE vertex shader. */
    static FColor Tint(int Material,const Profile& Style)
    {
        constexpr uint32 Shades[][6]={
            {0xf6d5bd,0xe7ae87,0xbd8261,0x965c44,0x71412f,0x482b24},
            {0x235a59,0x835238,0x713238,0x404f75,0x596136,0xb6a27c},
            {0x302725,0x482f23,0x75452a,0x382e36,0x6a5237,0x292d32},
            {0x513423,0x667344,0x397676,0x46709a,0x848682,0xab762b},
            {0x201916,0x382119,0x814429,0xc99454,0x867a6b,0xd4cabc}};
        const int* V=Style.Value;
        const uint32 Colors[]={Shades[0][V[Skin]],Shades[1][V[Tunic]],0x353035,Shades[2][V[Leather]],
            0xeee5cd,Shades[3][V[Eyes]],0x120e0c,Shades[4][V[Dye]],0x994a40,0xcb9349};
        const uint32 C=Material==14?0xc2b59b:Material==15?0x827665:
            Material==16?0xaaa18d:Material==2?0x353035:Colors[Material<10?Material:7];
        return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)).ToFColor(false);
    }

    /** Share vertices within a material, keeping garment and face colours separate at seams. */
    template<size_t N,size_t F>
    static void Assemble(UProceduralMeshComponent& Mesh,const Profile& Style,const short (&Points)[N][3],const unsigned short (&Faces)[F][4])
    {
        TArray<FVector> Positions,Normals;
        TArray<int32> Indices,Lookup;
        TArray<FColor> Colors;
        TArray<int32> Layers;
        Lookup.Init(INDEX_NONE,static_cast<int32>(N)*14);
        Positions.Reserve(N); Indices.Reserve(3*F);
        for(const auto& FaceData:Faces) {
            const int32 M=FaceData[0];
            if(!Style.Show(M)) continue;
            int32 Id[3];
            for(int32 I=0;I<3;++I) {
                const int32 K=FaceData[I+1];
                int32& Index=Lookup[K*14+M];
                if(Index==INDEX_NONE) {
                    const auto& A=Points[K];
                    const Point B=Fit(Style,A[0]*.01,A[1]*.01,A[2]*.01);
                    Index=Positions.Add(FVector(B.X,B.Y,B.Z));
                    Normals.Add(FVector::ZeroVector);
                    const double T=B.Z/Style.Cm();
                    const int FabricId=Style.Fabric(M,A[0]*.01,T);
                    Colors.Add(Tint(FabricId,Style));
                    if(FabricId==1 || FabricId==2 || (M==0 && FabricId==3) ||
                       (FabricId==3 && T<.26)) Layers.Add(Index);
                }
                Id[I]=Index;
            }
            const FVector Normal=FVector::CrossProduct(Positions[Id[1]]-Positions[Id[0]],Positions[Id[2]]-Positions[Id[0]]);
            if(Normal.IsNearlyZero()) continue;
            for(int32 K:Id) Normals[K]+=Normal;
            Indices.Add(Id[0]); Indices.Add(Id[2]); Indices.Add(Id[1]);
        }
        for(auto& Normal:Normals) Normal.Normalize();
        // Offset fitted layers along their own surface, including the fingers.
        for(int32 I:Layers) Positions[I]+=Normals[I]*.45;
        Mesh.CreateMeshSection(0,Positions,Indices,Normals,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
    }

    /** Rebuild only when the preview explicitly refreshes, never on a frame tick. */
    bool Rebuild(UProceduralMeshComponent& Mesh,const Profile& Style)
    {
        // The dedicated preview shader keeps the palette legible without world lighting.
        auto* Shader=SurvivalArt::Find(TEXT("AvatarPreviewV2"));
        if(!Shader) Shader=SurvivalArt::Find(TEXT("AvatarV1"));
        if(!Shader) return false;
        if(Style.Value[Body]) Assemble(Mesh,Style,malePoints,maleFaces);
        else Assemble(Mesh,Style,femalePoints,femaleFaces);
        Mesh.SetMaterial(0,Shader);
        return true;
    }
}
