#include "SurvivalAvatarView.h"
#include "SurvivalArt.h"
#include "SurvivalFaceSurface.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace SurvivalAvatar {
#include "SurvivalAvatarFemale.inl"
#include "SurvivalAvatarMale.inl"

    /** Convert the selected sRGB swatch to the linear bytes read by the UE vertex shader. */
    static FColor Tint(int Material,const Profile& Style)
    {
        const int* V=Style.Value;
        const uint32 Colors[]={SwatchColor(Style,0,V[Skin]),Shades[1][V[Tunic]],0x353035,Shades[2][V[Leather]],
            Style.Kind()==Ancestry::Orc?0xead6a7u:0xeee5cdu,Shades[3][V[Eyes]],0x120e0c,Shades[4][V[Dye]],0x994a40,0xcb9349};
        const uint32 C=Material==14?0xc2b59b:Material==15?0x827665:
            Material==16?0xaaa18d:Material==2?0x353035:Colors[Material<10?Material:7];
        return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)).ToFColor(false);
    }

    /** Share vertices within a material, keeping garment and face colours separate at seams. */
    static void Assemble(UProceduralMeshComponent& Mesh,const Profile& Style,const Studio::FaceSurface& Surface,const Pose& PoseVertex)
    {
        const auto& Points=Surface.points;
        const auto& Faces=Surface.triangles;
        const int32 N=int32(Points.size()),F=int32(Faces.size());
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
            if(M==7 || !Style.Show(M)) continue;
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
        // Shared skin and lip positions must not create a bright normal seam.
        // Average only on the mouth patch, in posed space for animated characters.
        TArray<FVector> LipNormals;
        LipNormals.SetNumZeroed(N);
        for(const auto& Tri:Faces){
            if(Tri[0]!=8 && Tri[0]!=0)continue;
            const auto& R=Points[Tri[1]];
            if(R[1]<1050. || std::abs(R[0])>400. || std::abs(Studio::HeightOf(Style)-R[2]*.01-17.)>2.3)continue;
            const int32 A=Lookup[Tri[1]*14+Tri[0]],B=Lookup[Tri[2]*14+Tri[0]],C=Lookup[Tri[3]*14+Tri[0]];
            const FVector Sum=Normals[A]+Normals[B]+Normals[C];
            for(int32 I=1;I<=3;++I)LipNormals[Tri[I]]+=Sum;
        }
        for(int32 K=0;K<N;++K){
            if(LipNormals[K].IsNearlyZero())continue;
            const auto& R=Points[K];
            const double Weight=.78*Blend((Studio::HeightOf(Style)-R[2]*.01-17.)/1.65)*Studio::Smooth((365.-std::abs(R[0]))/115.);
            for(int32 Mat:{0,8}){
                const int32 Index=Lookup[K*14+Mat];
                if(Index!=INDEX_NONE)Normals[Index]=(Normals[Index]*(1.-Weight)+LipNormals[K].GetSafeNormal()*Weight).GetSafeNormal();
            }
        }
        const int32 Rows=Studio::FaceSurface::BrowRows,Steps=Studio::FaceSurface::BrowSteps;
        const auto RootTint=Studio::Mix(Swatch[7],{.034,.020,.013},.55);
        const int32 BrowStart=Positions.Num();
        for(const auto& Hit:Surface.brows){
            if(Hit.a<0)break;
            const int32 A=Lookup[Hit.a*14],B=Lookup[Hit.b*14],C=Lookup[Hit.c*14];
            const FVector Normal=(Normals[A]*Hit.u+Normals[B]*Hit.v+Normals[C]*Hit.w).GetSafeNormal();
            const FVector P=Positions[A]*Hit.u+Positions[B]*Hit.v+Positions[C]*Hit.w;
            Positions.Add(P+Normal*(.018+.016*Hit.coverage));
            Normals.Add(Normal);
            const auto Under=[&](double X,double Y,double Z){
                return (X*Hit.u+Y*Hit.v+Z*Hit.w)/255.;
            };
            const Studio::Tone SkinTone{Under(Colors[A].R,Colors[B].R,Colors[C].R),
                Under(Colors[A].G,Colors[B].G,Colors[C].G),Under(Colors[A].B,Colors[B].B,Colors[C].B)};
            Colors.Add(ToByte(Studio::Mix(SkinTone,RootTint,Hit.coverage)));
        }
        for(int32 Bank=0;Bank<2;++Bank)for(int32 J=1;J<Steps;++J)for(int32 K=1;K<Rows;++K){
            const int32 D=BrowStart+(Bank*Steps+J)*Rows+K;
            if(D>=Positions.Num())continue;
            const int32 A=D-Rows-1,B=Bank?D-Rows:D-1,C=Bank?D-1:D-Rows;
            Indices.Add(A);Indices.Add(B);Indices.Add(C);
            Indices.Add(C);Indices.Add(B);Indices.Add(D);
        }
        // Place soft-edged marks on the posed triangle, following its normal and skin colour.
        if(Style.Value[Freckles]){
            for(const auto& Tri:Faces){
                if(Tri[0]!=0)continue;
                const auto RestPoint=[&](int32 K){
                    const auto& R=Points[K];
                    return Point{R[1]*.01,R[0]*.01,R[2]*.01};
                };
                const int32 A=Lookup[Tri[1]*14],B=Lookup[Tri[2]*14],C=Lookup[Tri[3]*14];
                Studio::Scatter(Style,RestPoint(Tri[1]),RestPoint(Tri[2]),RestPoint(Tri[3]),
                    unsigned(Tri[1])*73856093u ^ unsigned(Tri[2])*19349663u ^ unsigned(Tri[3])*83492791u,
                    [&](Point Q,double U,double V,double W,double Radius,double Opacity,double Facing){
                        const FVector Axis=(Positions[B]-Positions[A]).GetSafeNormal();
                        const FVector Out=FVector::CrossProduct(Axis,Positions[C]-Positions[A]).GetSafeNormal()*Facing;
                        const FVector Up=FVector::CrossProduct(Out,Axis);
                        const FVector Center=Positions[A]*U+Positions[B]*V+Positions[C]*W+Out*.013;
                        const FVector Shade=(Normals[A]*U+Normals[B]*V+Normals[C]*W).GetSafeNormal();
                        const auto Base=Studio::Pigment(Style,0,Q.Y,Q.X,Q.Z,Swatch[0],Swatch[0],Swatch[7]);
                        const auto Ink=Studio::Mix(Base,{Base.r*.47,Base.g*.28,Base.b*.19},Opacity);
                        const int32 Start=Positions.Add(Center);
                        Normals.Add(Shade);Colors.Add(ToByte(Ink));
                        for(int32 J=0;J<8;++J){
                            const double Angle=Studio::Circle*J/8.;
                            Positions.Add(Center+(Axis*std::cos(Angle)+Up*(.86*std::sin(Angle)))*Radius);
                            Normals.Add(Shade);Colors.Add(ToByte(Base));
                            Indices.Add(Start);Indices.Add(Start+1+(J+1)%8);Indices.Add(Start+1+J);
                        }
                    });
            }
        }
        // Offset fitted layers along their own surface, including the fingers.
        for(int32 I:Layers) Positions[I]+=Normals[I]*.45;
        Mesh.CreateMeshSection(0,Positions,Indices,Normals,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
    }

    /** Rebuild only when the preview explicitly refreshes, never on a frame tick. */
    bool Rebuild(UProceduralMeshComponent& Mesh,const Profile& Style,const Pose& PoseVertex)
    {
        auto* Shader=SurvivalArt::Find(TEXT("AvatarV1"));
        if(!Shader) return false;
        if(Style.Value[Body]){
            static const Studio::FaceSurface MaleSurface(malePoints,maleFaces,Studio::HeightOf(Style));
            Assemble(Mesh,Style,MaleSurface,PoseVertex);
        }else{
            static const Studio::FaceSurface FemaleSurface(femalePoints,femaleFaces,Studio::HeightOf(Style));
            Assemble(Mesh,Style,FemaleSurface,PoseVertex);
        }
        Mesh.SetMaterial(0,Shader);
        return true;
    }
}
