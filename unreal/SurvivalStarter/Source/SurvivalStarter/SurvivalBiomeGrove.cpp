#include "SurvivalSceneryActor.h"
#include "SurvivalLocalLoot.h"
#include "SurvivalArrowAnchor.h"
#include "SurvivalValleyModel.h"
#include "SurvivalArt.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace DzGrove {
using Vec=FVector;
const Vec Up(0,0,1);
/** A horizontal radial vector in centimetres. */
static Vec Ray(double Angle,double Radius){return Vec(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0);}
/** Batch trunks, crowns and undergrowth into a single non-blocking mesh per habitat. */
struct Grove {
    TArray<Vec> P,N;
    TArray<FColor> Colors;
    TArray<int32> Faces;
    FRandomStream R;
    int Kind;
    bool Layers=false;
    explicit Grove(int K):R(19371+K*7919),Kind(K){}
    double Range(float A,float B){return R.FRandRange(A,B);}
    /** Flat facets with clockwise front faces as in the terrain mesh. */
    void Tri(Vec A,Vec B,Vec C,Vec Color){
        const Vec Normal=Vec::CrossProduct(B-A,C-A).GetSafeNormal();
        if(Normal.IsNearlyZero())return;
        const int32 I=P.Num();
        Faces.Append({I,I+2,I+1});
        const Vec T=Color*Range(.82f,1.08f);
        const FColor Ink(uint8(FMath::Clamp(T.X,0.,255.)),uint8(FMath::Clamp(T.Y,0.,255.)),uint8(FMath::Clamp(T.Z,0.,255.)));
        for(const auto& V:{A,B,C}){P.Add(V);N.Add(Normal);Colors.Add(Ink);}
    }
    /** Taper along a limb with a stable cross-section even for horizontal branches. */
    void Limb(Vec A,Vec B,double Base,double Tip,Vec Color,int Sides=6){
        const Vec Z=(B-A).GetSafeNormal();
        const Vec U=Vec::CrossProduct(Z,FMath::Abs(Z.Z)>.91?Vec(1,0,0):Up).GetSafeNormal();
        const Vec V=Vec::CrossProduct(Z,U);
        Vec Prev=U;
        for(int J=1;J<=Sides;++J){
            const double T=J*6.283185307/Sides;
            const Vec Next=U*FMath::Cos(T)+V*FMath::Sin(T);
            Tri(A+Prev*Base,A+Next*Base,B+Next*Tip,Color);
            if(Tip>0)Tri(A+Prev*Base,B+Next*Tip,B+Prev*Tip,Color);
            Prev=Next;
        }
    }
    /** Irregular lower skirt, illuminated upper facets and a displaced crown. */
    void Tuft(Vec A,double Width,double Height,Vec Color,int Steps=8){
        Vec Last=A+Vec(Width,0,0);
        const Vec Top=A+Up*Height+Ray(Range(0,6.28f),Width*.17);
        for(int J=1;J<=Steps;++J){
            const Vec Next=J==Steps?A+Vec(Width,0,0):A+Ray(J*6.283185307/Steps,Width*Range(.78f,1.15f))+Up*Height*Range(-.21f,.14f);
            Tri(Last,Next,Top,Color);
            Tri(Next,Last,A-Up*Height*.51,Color*.42);
            Last=Next;
        }
    }
    TArray<ASurvivalSceneryActor::FTrunkSurface> Trunks;
    // Keep exactly the generated facets. No collision for players, leaves or grass.
    void Trunk(Vec A,Vec B,double Bottom,double Top,Vec Color,int Sides=6){
        const int32 First=P.Num();
        Limb(A,B,Bottom,Top,Color,Sides);
        auto& Surface=Trunks.AddDefaulted_GetRef();
        for(int32 I=First;I<P.Num();++I){
            Surface.Bounds+=P[I];
            Surface.Triangles.Add(P[I]);
        }
    }
    /** Six additional silhouettes share the same batched terrain mesh. */
    void RegionalTree(Vec Base,double H){
        const Vec Wood=Kind==9?Vec(19,14,12):Vec(51,29,13);
        const Vec Slant=Ray(Range(0,6.28f),H*.09);
        const Vec Top=Base+Up*H+Slant;
        if(Kind==8){
            for(int J=0;J<6;++J){
                const Vec End=Base+Ray(J*1.047,J?H*.28:0)+Up*H*(J?Range(.23f,.65f):.89);
                const double Width=H*(J?.065:.105);
                Trunk(Base,End,Width*1.28,Width,Vec(13,78,129));
                Limb(End,End+Up*Width*2.7,Width,0,Vec(59,201,232));
            }
            return;
        }
        Trunk(Base,Top,H*.056,H*.009,Wood,8);
        for(int J=0;J<9;++J){
            const double T=.28+J*.078;
            const Vec Fork=Base+(Top-Base)*T;
            const Vec Arm=Ray(2.4*J,H*(1.3-T)*.34);
            if(Kind==5){
                Tuft(Fork,H*(1.14-T)*.32,H*.32,Vec(9,Range(27,65),19),12);
            }else if(Kind==6){
                const Vec Head=Top+Arm+Up*Range(-42,26);
                Limb(Fork,Head,H*.022,3,Wood);
                Tuft(Head,H*.25,H*.078,Vec(159,52,9));
            }else if(Kind==9){
                const Vec Stub=Fork+Arm*.74+Up*H*.08;
                Limb(Fork,Stub,H*.021,3,Wood);
                Limb(Stub,Stub+Up*H*.22,5,0,Wood);
                Limb(Stub,Stub+Arm*.37,5,0,Vec(114,29,7));
            }else{
                const Vec Head=Fork+Arm+Up*H*.23;
                Limb(Fork,Head,H*.028,2,Wood);
                const Vec Leaf=Kind==4?Vec(54,113,15):Vec(161,9,24);
                for(int M=0;M<4;++M){
                    const Vec B=Head+Ray(M*1.57,H*.105);
                    Tuft(B,H*.166,H*.165,Leaf*Range(.66f,1.22f));
                    if(Kind==7)Tuft(B-Up*H*.096,12,17,Vec(248,47,51));
                }
            }
        }
    }
    /** Birch, weeping willow, alpine spruce and a leafless thorn tree. */
    void Tree(Vec Base,double H){
        if(Kind>=4){RegionalTree(Base,H*(Kind==7?.57:Kind==6?.68:Kind==5?1.14:.84));return;}
        const Vec Bark=Kind==0?Vec(156,137,104):Kind==3?Vec(32,16,30):Vec(45,28,16);
        const Vec Lean=Ray(Range(0,6.28f),H*(Kind==2?.017:.084));
        const Vec Tip=Base+Up*H+Lean;
        const double W=H*(Kind==0?.028:.047);
        Trunk(Base,Tip,W,1,Bark,8);
        for(int J=0;J<5;++J)Limb(Base+Up*H*.16,Base+Ray(J*1.257,3*W),W*.65,2,Bark);
        if(Kind==0)for(int J=1;J<9;++J){
            const double F=.05*J;
            const Vec At=Base+(Tip-Base)*F;
            Limb(At,At+Up*Range(3,9),W*(1.06-F),W*(1.05-F),Vec(32,23,19));
        }
        const double Start=Range(0,6.28f);
        for(int J=0;J<11;++J){
            const double F=.32+.056*J;
            const Vec At=Base+(Tip-Base)*F;
            const double Angle=Start+J*2.39996;
            const Vec Out=Ray(Angle,H*(1.23-F)*(Kind==0?.21:.35));
            if(Kind==2){
                const double Width=H*(1.08-F)*.29;
                Tuft(At,Width,H*.21,Vec(10,44,41),13);
                Tuft(At+Up*H*.036,Width*.91,H*.19,Vec(171,209,231),13);
                continue;
            }
            const Vec Fork=At+Out*.55+Up*H*.07;
            const Vec End=At+Out+Up*H*.185;
            Limb(At,Fork,W*.45,W*.26,Bark);
            Limb(Fork,End,W*.28,1,Bark);
            if(Kind==3){
                for(int K=-1;K<=1;++K){
                    const Vec Thorn=Fork+Ray(Angle+K*1.1,H*.11)+Up*H*(.24+.05*K);
                    Limb(Fork,Thorn,W*.21,0,Vec(55,28,48));
                    Tuft(Thorn,H*.022,H*.041,Vec(171,36,113),5);
                }
            }else{
                const Vec Leaf=Kind==0?Vec(202,Range(46,125),6):Vec(20,Range(56,102),43);
                for(int K=0;K<6;++K){
                    const Vec Clump=End+Ray(K*1.047,H*.068)+Up*Range(-32,35);
                    Tuft(Clump,H*.096,H*.114,Leaf*Range(.6f,1.22f));
                    if(Kind==1){
                        const Vec Strand=Clump+Ray(K*1.047,H*.057);
                        Limb(Strand,Strand-Up*H*Range(.18f,.46f),H*.026,0,Leaf*.74,4);
                    }
                }
            }
        }
    }
    /** Distinct herb layers, with toadstools in the wet wood and amethyst spires in the thorns. */
    void Plants(Vec A,double Size){
        const Vec Palette[]={Vec(136,82,9),Vec(23,75,47),Vec(46,90,112),Vec(70,23,78),
            Vec(73,119,17),Vec(14,44,21),Vec(171,72,17),Vec(97,21,34),Vec(12,75,116),Vec(39,23,19)};
        for(int J=0;J<9;++J){
            const Vec D=Ray(2.4*J,Size);
            Tri(A+D*.1,A+D*.71+Up*Size*Range(.38f,1.51f),A+Ray(2.4*J+.95,Size*.28),Palette[Kind]);
        }
        if(Kind>=4){
            const Vec Buds[]={Vec(252,201,40),Vec(14,71,22),Vec(228,105,19),Vec(253,53,102),Vec(77,223,246),Vec(252,48,3)};
            if(Kind==9 || Kind==8){
                Tuft(A,Size*.94,Size*1.22,Kind==9?Vec(31,25,26):Vec(21,87,135));
                Limb(A+Up*Size*.6,A+Up*Size*1.53,Size*.45,0,Buds[Kind-4],5);
            }else if(Kind==5){
                for(int J=0;J<4;++J)Tuft(A+Up*Size*.24*J,Size*(.95-.17*J),Size*.6,Buds[1],6);
            }else{
                const Vec Bud=A+Up*Size*1.34;
                Limb(A,Bud,2,1,Palette[Kind],3);
                for(int J=0;J<5;++J)Tri(Bud,Bud+Ray(J*1.257,Size*.43)+Up*6,Bud+Ray(J*1.257+.97,Size*.43)+Up*6,Kind==4 && Size<28?Vec(243,239,197):Buds[Kind-4]);
            }
        }else if(Kind==1){
            const Vec Head=A+Up*Size*1.56;
            Limb(A,Head,Size*.19,Size*.13,Vec(180,151,82));
            Tuft(Head,Size*.68,Size*.48,Vec(197,22,6));
            for(int J=0;J<5;++J)Tuft(Head+Ray(J*1.257,Size*.31)+Up*Size*.265,Size*.086,Size*.07,Vec(238,206,137),5);
        }else if(Kind==3){
            for(int J=0;J<3;++J){
                const Vec Tip=A+Ray(J*2.094,Size*.45)+Up*(Size*(1.22+J*.52));
                Limb(A,Tip,Size*.24,Size*.21,Vec(74,19,131));
                Limb(Tip,Tip+Up*Size*.51,Size*.21,0,Vec(186,65,215));
            }
        }else{
            Tuft(A+Up*Size,Size*.29,Size*.28,Kind==0?Vec(243,175,29):Vec(118,201,245),6);
        }
    }
    /** Root even small plants on the interpolated collision triangles. */
    void Grow(){
        const auto C=DzHabitat::Centre(Kind);
        for(int J=0;J<2030;++J){
            const bool Large=J<(Kind==4?27:Kind==6?47:Kind==5?177:Kind>=7?103:132);
            const Vec D=Ray(Range(0,6.2832f),J%5?5500*FMath::Sqrt(R.FRand()):Range(350,1850));
            const double X=C.x+D.X,Y=C.y+D.Y;
            if(Kind==4 && (std::hypot(X,Y)<3200 || std::min(std::abs(X),std::abs(Y))<560))continue;
            if(!DzValley::Inside(X,Y,250) || R.FRand()>DzHabitat::Cover(Kind,X,Y))continue;
            if(DzValley::NearSatellite(X,Y,Large?240:95))continue;
            if(std::hypot(X-DzValley::Hub(DzValley::Index(X)),Y-DzValley::Hub(DzValley::Index(Y)))<(Large?1370:430))continue;
            if(Large && (D.Size2D()<1120 || (D.X>0 && D.X<1800 && FMath::Abs(D.Y)<820)))continue;
            const Vec A(X,Y,DzValley::SurfaceZ(X,Y)-(Large?37.:2.));
            if(Large)Tree(A,Range(440,940));
            else if(Layers && Kind==2 && J%3==0){
                // Keep the original scattering stream but leave the snow to the terrain layer.
                const int32 Count=P.Num(),Triangles=Faces.Num();
                Tuft(A,Range(60,175),Range(19,54),Vec(169,203,225));
                P.SetNum(Count,EAllowShrinking::No);N.SetNum(Count,EAllowShrinking::No);
                Colors.SetNum(Count,EAllowShrinking::No);Faces.SetNum(Triangles,EAllowShrinking::No);
            }
            else if(Kind==2 && J%3==0)Tuft(A,Range(60,175),Range(19,54),Vec(169,203,225));
            else Plants(A,Range(12,44));
        }
    }
};
}
/** No per-plant tick, collision or replication. */
void ASurvivalSceneryActor::GrowBiomes(){
    auto* Ink=SurvivalArt::Find(TEXT("AvatarV1"));
    if(!Ink)return;
    Trunks.Reset();
    for(int K=0;K<DzHabitat::Count;++K){
        DzGrove::Grove Patch(K);
        Patch.Layers=GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZVista"));
        Patch.Grow();
        Trunks.Append(MoveTemp(Patch.Trunks));
        // Permanent beds with a pair of golden shoots. HUD shows regrowth.
        for(int N=0;N<DzLoot::Nodes;++N){
            const auto Site=DzLoot::Spot(K,N);
            const FVector Bed(Site.x,Site.y,DzValley::SurfaceZ(Site.x,Site.y));
            Patch.Plants(Bed,56);
            for(int Side:{-1,1}){
                const auto Tip=Bed+FVector(Side*24,0,66);
                Patch.Limb(Bed,Tip,5,3,FVector(113,102,36));
                Patch.Tuft(Tip,12,22,FVector(255,191,52));
            }
        }
        if(Patch.Layers){
            // A second deterministic stream keeps all harvest sites and loot beds identical.
            auto C=DzHabitat::Centre(K);
            DzGrove::Grove Extra(K);
            Extra.R.Initialize(50731+K*613);
            using V=FVector;
            const V Leaf[]={V(139,54,4),V(3,53,33),V(40,67,86),V(56,12,39),V(41,95,12),
                V(6,44,21),V(133,63,12),V(111,12,18),V(16,87,98),V(19,11,8)};
            const V Petal[]={V(219,133,18),V(225,181,125),V(156,217,248),V(225,82,135),V(244,214,105),
                V(72,113,35),V(229,135,44),V(249,106,108),V(101,225,249),V(238,48,4)};
            for(int J=0;J<415;++J){
                double Phi=Extra.Range(0,6.2832f);
                const V D=DzGrove::Ray(Phi,J%3?Extra.Range(700,5250):Extra.Range(360,2120));
                double X=C.x+D.X,Y=C.y+D.Y;
                if(DzHabitat::Cover(K,X,Y)<.25 || FMath::Min(FMath::Abs(X),FMath::Abs(Y))<560. ||
                   std::hypot(X,Y)<3200. || DzValley::NearSatellite(X,Y,140.) ||
                   std::hypot(X-DzValley::Hub(DzValley::Index(X)),Y-DzValley::Hub(DzValley::Index(Y)))<460.)continue;
                const V Foot(X,Y,DzValley::SurfaceZ(X,Y)-5);
                const V Up(0,0,1);
                const double Tall=Extra.Range(17,48);
                if(J%6==0){
                    const V Slate=K==9?V(16,12,14):K==2 || K==8?V(29,48,68):V(33,31,26);
                    for(int H=0;H<3;++H){
                        const V A=Foot+DzGrove::Ray(Phi+H*2.18,Tall*H*.55);
                        const auto RockTint=Slate*Extra.Range(.69f,1.4f);
                        const double R0=Tall*(1.28-.36*H);
                        const double Rise=R0*Extra.Range(.52f,1.05f);
                        V Tops[7],Feet[7];
                        const V Crest=A+Up*Rise+DzGrove::Ray(Phi+.73,.27*R0);
                        for(int B=0;B<7;++B){
                            V Rad=DzGrove::Ray(Phi+B*.8976,R0*Extra.Range(.86f,1.23f));
                            Rad.Y*=.82;
                            Feet[B]=A+Rad*1.1-Up*R0*.28;
                            Tops[B]=Crest+Rad*.68-Up*Rise*Extra.Range(.08f,.48f);
                        }
                        for(int B=0;B<7;++B){
                            int Next=(B+1)%7;
                            Extra.Tri(Feet[B],Feet[Next],Tops[B],RockTint*.65);
                            Extra.Tri(Tops[B],Feet[Next],Tops[Next],RockTint*.83);
                            Extra.Tri(Tops[B],Tops[Next],Crest,RockTint);
                        }
                        if(K==2) Extra.Tuft(A+Up*Tall*.32,Tall*(1.17-.31*H),Tall*(1.13-.32*H),V(156,182,203),7);
                    }
                }else if(J%5==1 && K!=2 && K!=8 && K!=9){
                    for(int H=0;H<6;++H){
                        const V Tip=Foot+DzGrove::Ray(Phi+H*2.4,Tall*.77)+Up*Tall*Extra.Range(.29f,.95f);
                        Extra.Tuft(Tip,Tall*.96,Tall*.64,Leaf[K]*Extra.Range(.55f,1.11f),8);
                    }
                }else{
                    for(int H=0;H<16;++H){
                        const V Pos=Foot+DzGrove::Ray(Phi+H*2.4,Extra.Range(3,86));
                        const V RootPos(Pos.X,Pos.Y,DzValley::SurfaceZ(Pos.X,Pos.Y)-3.);
                        const V Dir=DzGrove::Ray(Phi+H*1.78,1);
                        const V Cross=V::CrossProduct(Dir,Up);
                        const V Bud=RootPos+(Dir*.48+Up)*Tall*Extra.Range(.53f,1.29f);
                        Extra.Tri(RootPos-Cross*5,RootPos+Cross*5,Bud,Leaf[K]*Extra.Range(.6f,1.12f));
                        if(H%4==0 && K!=5 && K!=9)Extra.Tuft(Bud,4.7,5.6,Petal[K],4);
                    }
                }
            }
            auto* Cover=NewObject<UProceduralMeshComponent>(this);
            Cover->SetupAttachment(Root);Cover->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Cover->SetCanEverAffectNavigation(false);Cover->SetCastShadow(true);
            Cover->RegisterComponent();Cover->SetWorldLocation(ValleyOrigin);
            Cover->CreateMeshSection(0,Extra.P,Extra.Faces,Extra.N,TArray<FVector2D>(),Extra.Colors,TArray<FProcMeshTangent>(),false);
            Cover->SetMaterial(0,Ink);Cover->SetCullDistance(14000.f);
        }
        auto* Mesh=NewObject<UProceduralMeshComponent>(this);
        Mesh->SetupAttachment(Root);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->RegisterComponent();
        Mesh->SetWorldLocation(ValleyOrigin);
        Mesh->CreateMeshSection(0,Patch.P,Patch.Faces,Patch.N,TArray<FVector2D>(),Patch.Colors,TArray<FProcMeshTangent>(),false);
        Mesh->SetMaterial(0,Ink);
        Mesh->SetCullDistance(17500.f);
        UE_LOG(LogTemp,Display,TEXT("BiomeGrove id=%d faces=%d"),K,Patch.Faces.Num()/3);
    }
}

// Limit the arrow ray to the first blocking level surface in this simulation step.
bool ASurvivalSceneryActor::TraceTrunk(const FVector& A,const FVector& B,FVector& Contact)const{
    const FVector Start=A-ValleyOrigin,Delta=B-A;
    FBox Segment(ForceInit);
    Segment+=Start;Segment+=Start+Delta;
    auto V=[](FVector P){return DzArrow::V{P.X,P.Y,P.Z};};
    DzArrow::Anchor Nearest;
    Nearest.depth=1.00000001;
    for(const auto& Trunk:Trunks){
        if(!Segment.Intersect(Trunk.Bounds))continue;
        const auto& T=Trunk.Triangles;
        for(int32 I=0;I+2<T.Num();I+=3)
            Nearest.test(I,I+1,I+2,V(T[I]),V(T[I+1]),V(T[I+2]),V(Start),V(Delta),0.);
    }
    if(Nearest.a<0)return false;
    Contact=A+Delta*Nearest.depth;
    return true;
}
