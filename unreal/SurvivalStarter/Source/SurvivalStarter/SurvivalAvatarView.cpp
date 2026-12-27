#include "SurvivalAvatarView.h"
#include "SurvivalArt.h"
#include "SurvivalPortrait.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace SurvivalAvatar {
#include "SurvivalAvatarFemale.inl"
#include "SurvivalAvatarMale.inl"

    /** Convert the selected sRGB swatch to the linear bytes read by the UE vertex shader. */
    static FColor Tint(int Material,const Profile& Style)
    {
        const int* V=Style.Value;
        const uint32 Colors[]={Shades[0][V[Skin]],Shades[1][V[Tunic]],0x353035,Shades[2][V[Leather]],
            0xeee5cd,Shades[3][V[Eyes]],0x120e0c,Shades[4][V[Dye]],0x994a40,0xcb9349};
        const uint32 C=Material==14?0xc2b59b:Material==15?0x827665:
            Material==16?0xaaa18d:Material==2?0x353035:Colors[Material<10?Material:7];
        return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)).ToFColor(false);
    }

    /** Share vertices within a material, keeping garment and face colours separate at seams. */
    template<size_t N,size_t F>
    static void Assemble(UProceduralMeshComponent& Mesh,const Profile& Style,const short (&Points)[N][3],const unsigned short (&Faces)[F][4],const Pose& PoseVertex)
    {
        TArray<FVector> Positions,Normals;
        TArray<int32> Indices,Lookup;
        TArray<FColor> Colors;
        TArray<int32> Layers;
        Lookup.Init(INDEX_NONE,static_cast<int32>(N)*14);
        Positions.Reserve(N); Indices.Reserve(3*F);
        const auto ToneOf=[&](int M){
            const auto C=Tint(M,Style);
            return Studio::Tone{C.R/255.,C.G/255.,C.B/255.};
        };
        const auto ToByte=[](Studio::Tone C){
            return FLinearColor(float(C.r),float(C.g),float(C.b)).ToFColor(false);
        };
        Studio::Tone Swatch[17];
        for(int I=0;I<17;++I)Swatch[I]=ToneOf(I);
        for(const auto& FaceData:Faces) {
            const int32 M=FaceData[0];
            if(!Style.Show(M)) continue;
            int32 Id[3];
            for(int32 I=0;I<3;++I) {
                const int32 K=FaceData[I+1];
                int32& Index=Lookup[K*14+M];
                if(Index==INDEX_NONE) {
                    const auto& A=Points[K];
                    Point B=Studio::Sculpt(Style,A[0]*.01,A[1]*.01,A[2]*.01,M);
                    if(PoseVertex) B=PoseVertex(B);
                    Index=Positions.Add(FVector(B.X,B.Y,B.Z));
                    Normals.Add(FVector::ZeroVector);
                    const double T=B.Z/Style.Cm();
                    const int FabricId=Style.Fabric(M,A[0]*.01,T);
                    auto Pigment=Studio::Pigment(Style,M,A[0]*.01,A[1]*.01,A[2]*.01,Swatch[FabricId],Swatch[0],Swatch[7]);
                    if(M==4 && A[1]*.01>(Style.Value[Body]?14.46:12.57))
                        Pigment={1.,.98,.94};
                    Colors.Add(ToByte(Pigment));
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
        Studio::Detail(Style,[&](Point Q,int M,double Brightness){
            if(PoseVertex)Q=PoseVertex(Q);
            Normals.Add(FVector::ZeroVector);
            Colors.Add(ToByte(Studio::ScaleTone(Swatch[M],Brightness)));
            return Positions.Add(FVector(Q.X,Q.Y,Q.Z));
        },[&](int I,int J,int K){
            const auto Nrm=FVector::CrossProduct(Positions[J]-Positions[I],Positions[K]-Positions[I]);
            Normals[I]+=Nrm;Normals[J]+=Nrm;Normals[K]+=Nrm;
            Indices.Add(I);Indices.Add(K);Indices.Add(J);
        });
        for(auto& Normal:Normals) Normal.Normalize();
        // Offset fitted layers along their own surface, including the fingers.
        for(int32 I:Layers) Positions[I]+=Normals[I]*.45;
        Mesh.CreateMeshSection(0,Positions,Indices,Normals,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
    }

    /** Rebuild only when the preview explicitly refreshes, never on a frame tick. */
    bool Rebuild(UProceduralMeshComponent& Mesh,const Profile& Style,const Pose& PoseVertex)
    {
        auto* Shader=SurvivalArt::Find(TEXT("AvatarV1"));
        if(!Shader) return false;
        if(Style.Value[Body]) Assemble(Mesh,Style,malePoints,maleFaces,PoseVertex);
        else Assemble(Mesh,Style,femalePoints,femaleFaces,PoseVertex);
        Mesh.SetMaterial(0,Shader);
        return true;
    }
}
