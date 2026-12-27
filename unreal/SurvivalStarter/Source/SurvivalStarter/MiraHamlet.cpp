#include "MiraHamlet.h"
#include "SurvivalClimateDirector.h"
#include "SurvivalEcology.h"
#include "SurvivalBrood.h"
#include "CollisionShape.h"
#include "MiraRoad.h"
#include "SurvivalCharacter.h"
#include "SurvivalSceneryActor.h"
#include "SurvivalArt.h"
#include "SurvivalAvatarView.h"
#include "SurvivalMentorModel.h"
#include "MiraWalkPose.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace {
FVector HamletPoint(const FVector& Origin,MiraRoad::Point P){
    return Origin+FVector(P.X,P.Y,P.Z);
}
}
AMiraResident::AMiraResident(){
    PrimaryActorTick.bCanEverTick=false;
    Figure=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Resident"));
    SetRootComponent(Figure);
    Figure->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Figure->SetCanEverAffectNavigation(false);
    Figure->SetGenerateOverlapEvents(false);
}
void AMiraResident::Dress(int K,int Index){
    auto Style=SurvivalMentor::Appearance();
    Style.Set(SurvivalAvatar::Body,(K+Index)%2);
    Style.Set(SurvivalAvatar::Hair,K+Index);
    Style.Set(SurvivalAvatar::Dye,K+Index*2);
    Style.Set(SurvivalAvatar::Tunic,Index+K);
    Style.Set(SurvivalAvatar::Leather,Index*2+K);
    Style.Set(SurvivalAvatar::Beard,Index==1&&Style.Value[SurvivalAvatar::Body]?1:0);
    Style.Set(SurvivalAvatar::Build,3+Index*2);
    Clock=Index*1.7+K;
    const auto Bind=[this](SurvivalAvatar::Point P){
        Arms.Add(SurvivalMentor::ArmWeight(P));return SurvivalMentor::RestPose(P);
    };
    if(!SurvivalAvatar::Rebuild(*Figure,Style,Bind)){
        UE_LOG(LogTemp,Warning,TEXT("Mira resident avatar unavailable in biome %d"),K);
        return;
    }
    if(const auto* Section=Figure->GetProcMeshSection(0)){
        for(const auto& V:Section->ProcVertexBuffer){Rest.Add(V.Position);RestNormals.Add(V.Normal);}
        Positions.SetNumUninitialized(Rest.Num());Normals.SetNumUninitialized(Rest.Num());
    }
}
void AMiraResident::Follow(int K,int Step,int Ms,int Index,const FVector& Origin,const FVector& Viewer,float Dt,const MiraRoad::Journey& J,bool Afraid){
    SetActorHiddenInGame(J.Bleed[Index]<0);
    if(J.Bleed[Index]<0)return;
    const auto Site=HamletPoint(Origin,MiraRoad::Position(J,K,Step,Ms,Index));
    const auto Offset=Site-GetActorLocation();
    const double Len=Offset.Size2D();
    const bool Walking=J.Carried!=Index&&Len>.01&&Len<30.&&Dt>0;
    if(Walking)Travelled+=Len;
    const double Run=Travelled;
    const double Range=FVector::Dist2D(Site,Viewer);
    const double Yaw=Walking?Offset.Rotation().Yaw:
        Range<380?(Viewer-Site).Rotation().Yaw:MiraRoad::Sites[K].Angle+90.+(Index-1)*32.;
    const double Facing=Dt<=0.?Yaw:SurvivalMentor::Turn(GetActorRotation().Yaw,Yaw,Dt);
    SetActorLocationAndRotation(Site,FRotator(0,Facing,0));
    Clock+=Dt;Delay-=Dt;
    Blend=FMath::Clamp(Blend+(Walking?1.:-1.)*Dt*6.,0.,1.);
    if(Delay>0||Range>5600||Rest.IsEmpty()||Rest.Num()!=Arms.Num())return;
    Delay=Range>2200?.1:1./24.;
    const double Hunched=(Afraid||J.Bleed[Index]>0)?1.:Step==6&&Ms>0?.6:0.;
    const double Wave=Step==5&&Ms==MiraRoad::EndMs&&Range<380?.7:0.;
    SurvivalMentor::PoseWalker(Figure.Get(),Rest,RestNormals,Positions,Normals,Arms,Run,Clock,Blend,Hunched,Wave,.05*FMath::Sin(Clock));
}

AMiraHamlet::AMiraHamlet(){
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Hamlet")));
    Hearth=CreateDefaultSubobject<UPointLightComponent>(TEXT("Lantern"));
    Hearth->SetupAttachment(GetRootComponent());
    Hearth->SetCastShadows(false);
    Hearth->SetAttenuationRadius(560.f);
    Hearth->SetLightColor(FLinearColor(1.f,.39f,.09f));
    Hearth->SetVisibility(false);
    TrapLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("TrapLight"));
    TrapLight->SetupAttachment(GetRootComponent());
    TrapLight->SetCastShadows(false);
    TrapLight->SetAttenuationRadius(480.f);
    TrapLight->SetVisibility(false);
}
void AMiraHamlet::Piece(double X,double Y,double Z,double W,double D,double H,const TCHAR* Mat,double Roll,bool Solid,bool Change){
    if(!Cube)return;
    const auto Ground=HamletPoint(Base,MiraRoad::At(Biome,X,Y));
    auto* Part=NewObject<UStaticMeshComponent>(this);
    Part->SetStaticMesh(Cube);Part->SetupAttachment(GetRootComponent());
    Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
    Part->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
    Part->SetRelativeScale3D(FVector(W,D,H)*.01);
    Part->SetRelativeLocationAndRotation(Ground-GetActorLocation()+FVector(0,0,Z),FRotator(0,MiraRoad::Sites[Biome].Angle,Roll));
    SurvivalArt::Apply(*Part,Mat);Part->RegisterComponent();
    if(Change)Details.Add(Part);
}
void AMiraHamlet::Open(int K,const FVector& Origin){
    Biome=K;Base=Origin;
    Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    for(int Side=-1;Side<=1;++Side){
        const double X=Side*MiraRoad::Span;
        Piece(X,302,70,410,228,280,Side==1?TEXT("StoneWall"):TEXT("Timber"),0,true);
        for(int Sign:{-1,1}){
            Piece(X,302+Sign*72,249,464,184,22,Side==1?TEXT("Timber"):TEXT("Leather"),Sign*30);
            Piece(X+Sign*185,172,78,21,24,285,TEXT("Timber"));
            Piece(X+Sign*130,171,129,67,13,72,TEXT("StoneWall"));
            Piece(X+Sign*130,158,129,9,14,78,TEXT("Timber"));
        }
        Piece(X,176,77,87,20,174,TEXT("Leather"));
        Piece(X+140,315,285,49,46,145,TEXT("StoneWall"));
        if(Side==1)for(int J=-3;J<=3;++J)Piece(X+J*58,147,94,12,16,215,TEXT("Timber"));
        if(Side==-1)Piece(X,145,192,132,27,19,TEXT("Brass"));
    }
    // Mark each household with its own timber rack and bundles from the local trade.
    for(int I=0;I<2+K%3;++I){
        const int Height=46+((K*7+I*3)%5)*13;
        Piece(285+I*43,295,Height*.5,38,78,Height,K%2?TEXT("Leather"):TEXT("Timber"));
        Piece(285+I*43,295,Height+3,13,82,8,TEXT("Brass"));
    }
    for(int J=0;J<MiraRoad::People;++J){
        FActorSpawnParameters Args;Args.Owner=this;Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Person=GetWorld()->SpawnActor<AMiraResident>(HamletPoint(Base,MiraRoad::Walker(K,0,0,J)),FRotator(0,MiraRoad::Sites[K].Angle+90,0),Args);
        Residents.Add(Person);
        if(Person)Person->Dress(K,J);
    }
}
AMiraResident* AMiraHamlet::PlaceResident(int Style,double X,double Y,double Lift){
    FActorSpawnParameters Args;Args.Owner=this;Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const auto Site=HamletPoint(Base,MiraRoad::At(Biome,X,Y))+FVector(0,0,Lift);
    auto* Person=GetWorld()->SpawnActor<AMiraResident>(Site,FRotator(0,MiraRoad::Sites[Biome].Angle-90,0),Args);
    if(Person){Person->Dress((Biome+4)%10,Style);Staff.Add(Person);}
    return Person;
}
void AMiraHamlet::Decorate(int Phase,const MiraRoad::Journey& Family){
    const int Losses=Family.Lost();
    RescuePlan=0;
    for(auto& Person:Staff)if(IsValid(Person.Get()))Person->Destroy();
    Staff.Reset();Herbalist.Reset();HerbLitter.Reset();GardenPlants.Reset();
    for(auto& Person:Watchmen)Person.Reset();
    for(auto& Person:Patients)Person.Reset();
    ShotTarget.Reset();Shaft.Reset();FlightEnd=0;
    for(auto& Prop:Details)if(IsValid(Prop.Get()))Prop->DestroyComponent();
    Details.Reset();State=Phase;Graves=Losses;
    for(int I=0;I<Losses;++I){
        const int Memorial=-390-I*80;
        Piece(Memorial,245,21,64,100,55,TEXT("StoneWall"),0,false,true);
        Piece(Memorial,245,80,11,14,113,TEXT("Timber"),0,false,true);
        Piece(Memorial,245,106,52,15,10,TEXT("Timber"),0,false,true);
    }
    if(HasClinic){
        const double Ward=MiraRoad::Infirmary.X;
        for(int Sign:{-1,1}){
            Piece(Ward+150*Sign,190,103,15,15,255,TEXT("Timber"),0,true,true);
            Piece(Ward+150*Sign,400,103,15,15,255,TEXT("Timber"),0,true,true);
            Piece(Ward,295+Sign*76,231,369,187,14,TEXT("Cloth"),Sign*25,false,true);
        }
        Piece(Ward,413,87,315,20,230,TEXT("Timber"),0,true,true);
        Piece(Ward+76,294,19,80,164,50,TEXT("StoneWall"),0,true,true);
        Piece(Ward+76,294,54,76,151,23,TEXT("Cloth"),0,false,true);
        Piece(Ward,169,186,95,11,45,TEXT("Leather"),0,false,true);
        Piece(Ward,161,185,55,7,9,TEXT("Brass"),0,false,true);
        Piece(Ward,160,185,9,7,34,TEXT("Brass"),0,false,true);
        if(Family.Expansion>=1){
            Piece(Ward-78,294,19,80,164,50,TEXT("StoneWall"),0,false,true);
            Piece(Ward-78,294,54,76,151,23,TEXT("Cloth"),0,false,true);
        }
        if(Family.Expansion==2){
            Piece(Ward,130,220,322,118,10,TEXT("Cloth"),0,false,true);
            for(int Sign:{-1,1})Piece(Ward+128*Sign,105,201,14,14,30,TEXT("Brass"),0,false,true);
        }
        for(int N=0;N<Family.Delivery;++N){
            Piece(Ward+186,241+N*70,25,56,60,54,TEXT("Timber"),0,false,true);
            Piece(Ward+186,241+N*70,54,20,61,6,TEXT("Cloth"),0,false,true);
        }
        PlaceResident(1,Ward,MiraRoad::Infirmary.Y);
        if(Family.Pharmacy.Trail.Vengeance){
            const auto Grave=Family.Pharmacy.Trail.Grave();
            Piece(Grave.X,Grave.Y,48,10,12,112,TEXT("Timber"),0,false,true);
            Piece(Grave.X,Grave.Y,79,58,14,10,TEXT("Timber"),0,false,true);
            Piece(Grave.X,Grave.Y-9,58,22,6,27,TEXT("Brass"),0,false,true);
        }
        const auto& Plot=Family.Pharmacy.Plot;
        for(int Row=0;Row<Plot.Level;++Row){
            const double Y=230+100*Row;
            Piece(627,Y,12,52,84,24,TEXT("Leather"),0,false,true);
            if(Plot.Ruined()){
                Piece(631,Y,19,7,89,9,TEXT("Timber"),26,false,true);
                Piece(614,Y,16,6,56,11,TEXT("Timber"),-29,false,true);
                Piece(648,Y+21,13,16,34,13,TEXT("StoneWall"),0,false,true);
                continue;
            }
            for(int Sign:{-1,1}){
                Piece(627+Sign*25,Y,17,5,92,32,TEXT("Timber"),0,false,true);
                Piece(627,Y+Sign*44,17,48,5,32,TEXT("Timber"),0,false,true);
            }
            if(Cube)for(int N=-1;N<=1;++N){
                Piece(627+N*7,Y+N*21,34,11,14,24,TEXT("Cloth"),N*14,false,true);
                GardenPlants.Add(Details.Last());
                Piece(627+N*7,Y+N*21,49,12,12,10,TEXT("Brass"),0,false,true);
                GardenPlants.Add(Details.Last());
            }
        }
        if(!Plot.Ruined()&&Plot.Level>=2){
            Piece(657,333,28,6,284,7,TEXT("Brass"),0,false,true);
            Piece(637,500,36,49,43,72,TEXT("Timber"),0,false,true);
        }
        if(!Plot.Ruined()&&Plot.Level==3){
            for(int Sign:{-1,1})Piece(627+Sign*24,460,98,6,7,170,TEXT("Timber"),0,false,true);
            Piece(627,460,180,69,7,7,TEXT("Timber"),0,false,true);
            for(int N=-1;N<=1;++N)Piece(627+N*15,460,155,9,13,45,TEXT("Cloth"),N*9,false,true);
        }
        if(Family.Pharmacy.Hired){
            const auto P=Family.Pharmacy.Position();
            Herbalist=PlaceResident(0,P.X,P.Y);
            if(Cube)for(int N=0;N<3;++N){
                Piece(0,0,0,N?6:54,N?232:191,N?7:4,N?TEXT("Timber"):TEXT("Cloth"),0,false,true);
                HerbLitter.Add(Details.Last());
            }
            const auto Patch=Family.Pharmacy.Trail.Bed(Biome);
            for(int N=-2;N<=2;++N){
                Piece(Patch.X+N*11,Patch.Y,26,5,5,55,TEXT("Timber"),N*9,false,true);
                Piece(Patch.X+N*11,Patch.Y,57,12,16,16,TEXT("Brass"),N*9,false,true);
            }
            Piece(518,155,32,55,55,65,TEXT("Timber"),0,false,true);
            Piece(518,155,76,39,39,25,TEXT("Brass"),0,false,true);
            for(int Row:{285,400}){
                Piece(514,Row,14,54,93,26,TEXT("Timber"),0,false,true);
                for(int N=-1;N<=1;++N)Piece(514,Row+N*25,39,14,16,30,TEXT("Cloth"),N*22,false,true);
            }
        }
    }
    const bool Settled=Phase==5||Phase==6;
    const double X=Settled?MiraRoad::Direction(Phase)*MiraRoad::Span:0.;
    const auto& Outpost=Family.Post;
    const int Side=MiraRoad::Direction(Phase);
    if(Settled&&Outpost.Fort>=1){
        const double Shed=X+Side*404;
        Piece(Shed,302,58,248,172,184,TEXT("Timber"),0,true,true);
        Piece(Shed,302,169,282,211,21,TEXT("Leather"),-8,false,true);
        for(int I=-1;I<=1;++I)Piece(Shed+I*72,201,52,54,24,124,TEXT("Brass"),0,false,true);
    }
    if(Settled&&Outpost.Fort>=2){
        // Keep the approach from the old home and an exit opposite the beds open.
        for(int I=-10;I<=10;++I){
            if(I>=-2&&I<=2)continue;
            Piece(X+I*50,-527,70,53,33,210+(I%2)*18,TEXT("Timber"),0,true,true);
            Piece(X+I*50,521,70,53,33,213,TEXT("Timber"),0,true,true);
        }
        for(int I=-9;I<=9;++I){
            if(Outpost.Breach&&FMath::Abs(I)<3)continue;
            Piece(X+Side*559,I*52,73,34,54,224+(I%2)*17,TEXT("Timber"),0,true,true);
        }
        for(int Sign:{-1,1})Piece(X+Sign*325,-505,115,390,18,20,TEXT("Leather"),0,false,true);
    }
    if(Settled&&Outpost.Fort==3){
        const double Tower=X-Side*395;
        for(int A:{-1,1})for(int B:{-1,1})
            Piece(Tower+A*83,-320+B*76,145,22,22,375,TEXT("Timber"),0,true,true);
        Piece(Tower,-320,328,213,201,26,TEXT("Timber"),0,true,true);
        for(int Sign:{-1,1}){
            for(int Edge:{-1,1})Piece(Tower+Sign*92,-320+Edge*81,434,12,12,236,TEXT("Timber"),0,false,true);
            Piece(Tower+Sign*98,-320,354,14,195,32,TEXT("Timber"),0,true,true);
            for(int Edge:{-1,1})Piece(Tower+Sign*98,-320+Edge*74,396,14,42,82,TEXT("Timber"),0,true,true);
            Piece(Tower,-320+Sign*62,568,255,150,20,TEXT("Leather"),Sign*25,false,true);
        }
        if(Outpost.Ready(2)){
            Watchmen[2]=PlaceResident(2,Tower,-320,341);
            Arm(Watchmen[2].Get(),true,Outpost.Crew[2]);
        }
    }
    if(Outpost.Guards||(Settled&&Family.Inhabited())){
        for(int I=0;I<Outpost.Guards;++I)if(Outpost.Ready(I)){
            Watchmen[I]=Family.Inhabited()?PlaceResident(I,X-Side*(275+I*335),I?10:-114):
                PlaceResident(I,685+I*140,-65);
            if((Family.Medic.Carrier==I||Family.Pharmacy.Trail.Carrier==I)&&Watchmen[I].IsValid()){
                const auto P=Family.Medic.Carrier==I?Family.Medic.Site():Family.Pharmacy.Trail.Site();
                Watchmen[I]->SetActorLocation(HamletPoint(Base,MiraRoad::At(Biome,P.X,P.Y)));
            }
            Arm(Watchmen[I].Get(),false,Outpost.Crew[I]);
        }
        for(int I=0;I<3;++I){
            const auto& D=Outpost.Crew[I];
            if(!Outpost.Posted(I))continue;
            if(Outpost.Fallen&(1<<I)){
                Piece(-690-I*64,214,44,12,16,115,TEXT("Timber"),0,false,true);
                Piece(-690-I*64,214,76,45,17,11,TEXT("Brass"),0,false,true);
            }
            if(D.Bleed)Patients[I]=PlaceResident(I,X,0);
        }
    }
    if(Settled&&Outpost.Breach){
        for(int I=0;I<4;++I)Piece(X+I*38,-146,20,19,135,22,TEXT("Timber"),I*9,false,true);
    }
    if(Phase!=0){
        for(int J=0;J<3;++J)Piece(0,145,46+J*48,139,14,22,TEXT("Timber"),0,false,true);
        Piece(-140,-255,23,105,66,34,TEXT("Timber"),57,false,true);
    }
    if(Restored&&Settled){
        for(int I=0;I<MiraRoad::People;++I)if(Family.Bleed[I]<0){
            const auto Place=MiraRoad::Stop(MiraRoad::Direction(Phase),I);
            PlaceResident(I,Place.X,Place.Y);
        }
        Piece(X+248,85,87,16,14,195,TEXT("Timber"),0,false,true);
        Piece(X+248,85,160,86,20,50,TEXT("Brass"),0,false,true);
    }
    if(Phase==0||Settled){
        for(int J=-1;J<=1-(Restored?0:Losses);++J){
            Piece(X+J*139,-294,16,110,174,38,TEXT("Timber"),0,false,true);
            Piece(X+J*139,-294,46,95,162,20,Phase==6?TEXT("Leather"):TEXT("Cloth"),0,false,true);
        }
    }
    if(Phase==5){
        for(int Sign:{-1,1})Piece(X+Sign*238,-264,80,10,11,205,TEXT("Timber"),0,false,true);
        Piece(X,-264,180,480,5,5,TEXT("Leather"),0,false,true);
        for(int J=-2;J<=2;++J)Piece(X+J*83,-263,144,61,6,75,TEXT("Cloth"),0,false,true);
    }
    if(Phase==6){
        for(int J=-5;J<=5;++J)Piece(X+J*54,-398,61,24,25,178,TEXT("Timber"),0,false,true);
        Piece(X,-399,120,604,24,22,TEXT("Timber"),0,false,true);
    }
    Hearth->SetVisibility((Restored||Losses<3)&&(Phase==0||Settled));
    Hearth->SetIntensity(Outpost.Breach?125.f:Phase==6?550.f:3300.f);
    Hearth->SetWorldLocation(HamletPoint(Base,MiraRoad::At(Biome,X,83))+FVector(0,0,148));
}
void AMiraHamlet::Refresh(int Step,int Ms,const FVector& Viewer,float Dt,const MiraRoad::Journey& J,bool Afraid,bool Litter){
    const int Phase=Ms==0?0:Ms<MiraRoad::EndMs?1:Step;
    const int FortView=J.Post.Fort+4*J.Post.Breach+8*J.Post.Guards+32*J.Post.Appearance();
    const int WardStage=J.Expansion+3*J.Delivery+9*J.Pharmacy.Hired+18*J.Pharmacy.Trail.Patch+54*int(J.Pharmacy.Trail.Vengeance!=0)+108*J.Pharmacy.Plot.Level+432*int(J.Pharmacy.Plot.Ruined());
    if(WardView!=WardStage||Phase!=State||FortState!=FortView||Graves!=J.Lost()||HasClinic!=bool(J.Clinic)||Restored!=(J.Repair==3)){
        WardView=WardStage;
        FortState=FortView;HasClinic=J.Clinic!=0;Restored=J.Repair==3;
        Decorate(Phase,J);
    }
    const auto& Plot=J.Pharmacy.Plot;
    TrapFlash=FMath::Max(0.f,TrapFlash-Dt);
    TrapLight->SetVisibility(TrapFlash>0.f);
    if(TrapFlash>0.f)TrapLight->SetIntensity(TrapFlash*6800.f);
    // A sprung trap must not respawn the staff or cancel an arrow in flight.
    const int WorksStage=int(Plot.Fence>=0)+int(Plot.Fence>0)+3*(Plot.Trap+1)+9*Plot.Rails+27*Plot.Spikes+81*Plot.Kind+324*Plot.HiddenTrap+648*Plot.BrokenTrap+1296*Plot.Bait+2592*Plot.Decoy
        +5184*(Plot.LureTier[0]+3*Plot.LureTier[1])+46656*(Plot.Variant[0]+3*Plot.Variant[1]);
    if(WorksStage!=WorksView){
        WorksView=WorksStage;
        for(auto& Part:GardenWorks)if(IsValid(Part.Get()))Part->DestroyComponent();
        GardenWorks.Reset();
        const int PriorParts=Details.Num();
        // Open approach from the south. Keep the path to the clinic clear.
        if(Plot.Fence>=0){
            const bool Standing=Plot.Fence>0;
            for(int X:{535,696}){
                for(int N=0;N<4;++N)Piece(X,302+N*86,Standing?49:12,10,10,Standing?98:24,TEXT("Timber"),0,Standing,true);
                if(Standing&&Plot.Rails)for(int N=0;N<4;++N){
                    Piece(X,302+N*86,95,14,14,17,TEXT("Brass"),0,false,true);
                    if(Plot.Rails==2)Piece(X,302+N*86,27,19,19,54,TEXT("StoneWall"),0,false,true);
                }
                for(int Z:{32,74})Piece(X,431,Standing?Z:7,7,265,9,TEXT("Timber"),Standing?0:3,Standing,true);
            }
            Piece(615,560,Standing?50:9,168,10,Standing?72:10,TEXT("Timber"),0,Standing,true);
        }
        if(Plot.Decoy){
            Piece(420,-65,7,60,45,12,TEXT("Timber"),0,false,true);
            if(Plot.Variant[1]==1){
                for(int Sign:{-1,1})Piece(420,-65+Sign*17,27,56,6,40,TEXT("Brass"),Sign*35,false,true);
            }else if(Plot.Variant[1]==2){
                for(int Sign:{-1,1})Piece(420+Sign*23,-65,45,7,8,84,TEXT("Timber"),0,false,true);
                Piece(420,-65,81,54,9,8,TEXT("Timber"),0,false,true);
                Piece(420,-65,55,31,5,45,TEXT("Cloth"),0,false,true);
            }else{
                for(int N=-1;N<=1;++N)Piece(420+N*19,-65,24,7,9,38,TEXT("Timber"),N*14,false,true);
                Piece(420,-65,30,58,4,7,TEXT("Brass"),0,false,true);
            }
            for(int N=0;N<Plot.LureTier[1];++N)
                Piece(420,-81+32*N,17,59,5,12,TEXT("Brass"),0,false,true);
        }
        if(Plot.Bait){
            Piece(475,125,17,29,25,17,Plot.Variant[0]==1?TEXT("Leather"):Plot.Variant[0]==2?TEXT("Timber"):TEXT("Cloth"),0,false,true);
            Piece(475,125,27,15,12,8,TEXT("Leather"),0,false,true);
            for(int N=0;N<Plot.LureTier[0];++N)
                Piece(456+38*N,125,14,12,15,14,TEXT("Cloth"),0,false,true);
        }
        if(Plot.Trap>=0)for(int X:{475,690}){
            if(Plot.BrokenTrap){
                Piece(X-14,126,6,16,42,8,TEXT("Timber"),12,false,true);
                Piece(X+16,107,7,9,47,8,TEXT("Brass"),-15,false,true);
                continue;
            }
            if(Plot.HiddenTrap){
                for(int N=-2;N<=2;++N)Piece(X+N*11,116+N*3,6,14,55,9,TEXT("Leather"),N*4,false,true);
                continue;
            }
            Piece(X,125,5,50,35,9,TEXT("Timber"),0,false,true);
            if(Plot.Kind==1)Piece(X,125,16,10,12,25,TEXT("Cloth"),0,false,true);
            if(Plot.Kind==2)for(int Sign:{-1,1})Piece(X,125+Sign*19,13,56,7,17,TEXT("Leather"),Sign*35,false,true);
            if(Plot.Kind==3)Piece(X,125,18,23,23,32,TEXT("StoneWall"),0,false,true);
            for(int N=0;N<Plot.Spikes;++N)
                Piece(X,101-12*N,Plot.Trap?17:5,53,7,Plot.Trap?30:6,TEXT("Brass"),Plot.Trap?32:0,false,true);
            for(int N=-1;N<=1;++N)for(int Sign:{-1,1})
                Piece(X+N*15,125+Sign*14,Plot.Trap?20:9,6,6,Plot.Trap?31:9,TEXT("Brass"),Sign*(Plot.Trap?26:75),false,true);
        }
        while(Details.Num()>PriorParts)GardenWorks.Add(Details.Pop());
    }
    for(int N=0;N<GardenPlants.Num();++N){
        const bool Bloom=N%2!=0;
        GardenPlants[N]->SetVisibility(Plot.Planted&&Plot.Process<6000&&(!Bloom||Plot.Growth>=54000));
    }
    if(Herbalist.IsValid()){
        const auto P=J.Pharmacy.Position();
        const auto Spot=HamletPoint(Base,MiraRoad::At(Biome,P.X,P.Y));
        const auto Travel=Spot-Herbalist->GetActorLocation();
        const auto& T=J.Pharmacy.Trail;
        const bool Loaded=T.Carrier>=0&&Watchmen[T.Carrier].IsValid();
        const double Yaw=Loaded?Watchmen[T.Carrier]->GetActorRotation().Yaw:MiraRoad::Sites[Biome].Angle+180.;
        if(T.Body.Bleed){
            const FRotator Pose(0,Yaw,90);
            Herbalist->SetActorLocationAndRotation(Spot+FVector(0,0,Loaded?168:23)-Pose.RotateVector(FVector(0,0,90)),Pose);
        }else Herbalist->StandWatch(Spot,Travel.Size2D()>.01?Travel.Rotation().Yaw:Yaw,Dt,0.);
        for(int N=0;N<HerbLitter.Num();++N){
            HerbLitter[N]->SetVisibility(Loaded);
            if(!Loaded)continue;
            const FRotator Facing(0,Yaw,0);
            HerbLitter[N]->SetWorldLocationAndRotation(Spot+Facing.RotateVector(FVector(N==0?0:N==1?-29:29,0,149)),Facing);
        }
    }
    const bool InUse=Litter&&(J.Pharmacy.Trail.Hero||J.Medic.Evacuating||J.Carried>=0||J.Post.Evac>=0)&&GetOwner();
    for(int I=0;I<3;++I)if(auto* Patient=Patients[I].Get()){
        const auto& D=J.Post.Crew[I];
        const auto Home=MiraRoad::Goal(Biome,Step);
        const double U=Home.X+D.X,V=Home.Y+D.Y;
        const bool Loaded=InUse&&J.Post.Evac==I;
        const FVector Centre=Loaded?Viewer+FVector(0,0,76):Base+FVector(U,V,DzValley::SurfaceZ(U,V)+23.);
        const FRotator Pose(0,Loaded?GetOwner()->GetActorRotation().Yaw:MiraRoad::Sites[Biome].Angle,90);
        Patient->SetActorLocationAndRotation(Centre-Pose.RotateVector(FVector(0,0,90)),Pose);
    }
    if(InUse&&Cube&&StretcherParts.IsEmpty()){
        for(int N=0;N<3;++N){
            Piece(0,0,0,N?6:54,N?232:191,N?7:4,N?TEXT("Timber"):TEXT("Cloth"),0,false,true);
            StretcherParts.Add(Details.Pop());
        }
    }
    for(int N=0;N<StretcherParts.Num();++N){
        auto* Part=StretcherParts[N].Get();
        Part->SetVisibility(InUse);
        if(InUse){
            const FRotator Facing(0,GetOwner()->GetActorRotation().Yaw,0);
            Part->SetWorldLocationAndRotation(Viewer+Facing.RotateVector(FVector(N==0?0:N==1?-29:29,0,57)),Facing);
        }
    }
    for(int I=0;I<Residents.Num();++I)if(IsValid(Residents[I].Get())){
        Residents[I]->Follow(Biome,Step,Ms,I,Base,Viewer,Dt,J,Afraid);
        if(I==J.Carried&&GetOwner()){
            // Rotate the feet-rooted body across the shoulders with its waist over the carrier.
            const FRotator Body(0,GetOwner()->GetActorRotation().Yaw,90);
            Residents[I]->SetActorLocationAndRotation(Viewer+FVector(0,0,InUse?76:59)-Body.RotateVector(FVector(0,0,90)),Body);
        }
    }
    ShowMedic(J,Dt);
    if(InUse&&J.Pharmacy.Trail.Hero&&Herbalist.IsValid()){
        const FRotator Pose(0,GetOwner()->GetActorRotation().Yaw,90);
        Herbalist->SetActorLocationAndRotation(Viewer+FVector(0,0,76)-Pose.RotateVector(FVector(0,0,90)),Pose);
    }
    if(InUse&&J.Medic.Evacuating&&FieldWorker.IsValid()){
        const FRotator Pose(0,GetOwner()->GetActorRotation().Yaw,90);
        FieldWorker->SetActorLocationAndRotation(Viewer+FVector(0,0,76)-Pose.RotateVector(FVector(0,0,90)),Pose);
    }
}
void AMiraHamlet::EndPlay(const EEndPlayReason::Type Reason){
    if(FieldWorker.IsValid())FieldWorker->Destroy();
    for(auto& Person:Staff)if(IsValid(Person.Get()))Person->Destroy();
    for(auto& Person:Residents)if(IsValid(Person.Get()))Person->Destroy();
    Super::EndPlay(Reason);
}
void ASurvivalCharacter::ClearMiraHamlets(){
    for(auto& H:Hamlets){if(H.IsValid())H->Destroy();H.Reset();}
}
void AMiraHamlet::Guide(MiraRoad::Journey& J,int Step,int& Ms,int Delta,const FVector& Viewer,
    const TArray<FVector>& Threats,int& Alert){
    using namespace MiraRoad;
    Alert=0;
    if(!J.Moving()||!Delta)return;
    const auto WorldPoint=[&](XY P){return HamletPoint(Base,At(Biome,P.X,P.Y));};
    const auto Centre=WorldPoint(J.Get(J.Leader()));
    const bool Waiting=FVector::Dist2D(Centre,Viewer)>1200.;
    const double Angle=Sites[Biome].Angle*UE_PI/180.;
    const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
    TArray<XY> Danger;
    for(const FVector& Site:Threats){
        const auto D=Site-GetActorLocation();
        const XY P{D.X*C+D.Y*S,D.Y*C-D.X*S};
        for(int I=0;I<People;++I)if(J.Bleed[I]>=0&&J.Reaction(Gap(P,J.Get(I)),false)>=2){
            Danger.Add(P);break;
        }
    }
    const bool Afraid=!Danger.IsEmpty();
    if(Afraid)Alert=2;
    else if(J.Urgent()>=0){Alert=4;return;}
    else if(Waiting){Alert=1;return;}
    const int Dir=J.Stage==2?0:Direction(Step);
    // Stagger expensive path searches. All walkers still check their next step every frame.
    bool Planned=false;
    const int TickMs=FMath::Min(Delta,100);
    if(!Afraid)Ms=FMath::Min(EndMs-1,Ms+TickMs);
    bool Arrived=!Afraid;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(MiraWalker),false);
    const FCollisionShape Capsule=FCollisionShape::MakeCapsule(28.f,77.f);
    for(int I=0;I<People;++I){
        if(J.Bleed[I]!=0)continue;
        XY P=J.Get(I);
        const XY Goal=Stop(Dir,I);
        if(!Afraid&&Gap(P,Goal)<.2)continue;
        Arrived=false;
        if(!Afraid&&Ms<900*I)continue;
        const auto Clear=[&](XY A,XY B){
            if(!InLane(B))return false;
            for(int Other=0;Other<People;++Other)if(I!=Other&&J.Bleed[Other]>=0){
                const XY Peer=J.Get(Other);
                if(SegmentGap(A,B,Peer)<55.&&Gap(B,Peer)<=FMath::Max(55.,Gap(A,Peer)))return false;
            }
            const FVector From=WorldPoint(A),To=WorldPoint(B);
            if(FMath::Abs(From.Z-To.Z)>28.+.38*Gap(A,B))return false;
            const FVector Lift(0,0,94);
            return !GetWorld()->SweepTestByChannel(From+Lift,To+Lift,FQuat::Identity,ECC_Pawn,Capsule,Query);
        };
        Replan[I]-=TickMs;
        XY Next=P;
        if(Afraid){
            Replan[I]=0;
            auto Safety=[&](XY A){
                double Closest=851.;
                for(const XY& Prowler:Danger)Closest=FMath::Min(Closest,Gap(A,Prowler));
                return Closest;
            };
            double Best=Safety(P);
            if(J.Reaction(Best,false)==3)for(int N=0;N<12;++N){
                const double Yaw=N*UE_PI/6.;
                const XY Try{P.X+65.*FMath::Cos(Yaw),P.Y+65.*FMath::Sin(Yaw)};
                const double Safe=Safety(Try);
                if(Safe>Best&&Clear(P,Try)){Best=Safe;Next=Try;}
            }
        }else{
            if(Replan[I]<=0||Gap(Waypoint[I],P)<.2){
                if(Replan[I]>0&&Stalled[I]){Alert=3;continue;}
                if(Clear(P,Goal))Waypoint[I]=Goal;
                else{
                    if(Planned)continue;
                    Planned=true;
                    Waypoint[I]=Detour(P,Goal,Clear);
                }
                Stalled[I]=Gap(Waypoint[I],P)<.2;
                Replan[I]=Stalled[I]?650:950;
            }
            Next=Waypoint[I];
        }
        const double Len=Gap(P,Next);
        if(Len<.2){if(!Afraid)Alert=3;continue;}
        const double Fraction=FMath::Min(1.,TickMs*(Afraid?.165:.104)/Len);
        const XY To{P.X+(Next.X-P.X)*Fraction,P.Y+(Next.Y-P.Y)*Fraction};
        if(Clear(P,To))J.Put(I,To);
        else{Replan[I]=0;if(!Afraid)Alert=3;}
    }
    if(Arrived){
        J.Stage=J.Stage==2?1:3;
        Ms=J.Stage==3?EndMs:1;
        for(int& DelayMs:Replan)DelayMs=0;
    }
}
void ASurvivalCharacter::MiraNightKill(int Slot){
    if(!WildActors.IsValidIndex(Slot)||!WildActors[Slot].IsValid()||!WildClock.IsValid())return;
    const auto Time=WildClock->GetClimate();
    if(!DzEco::night(Time.Hour))return;
    for(int K=0;K<10;++K){
        auto& H=Hamlets[K];
        if(!H.IsValid()||H->Raider.Get()!=WildActors[Slot].Get())continue;
        H->Raider.Reset();
        auto& Fort=Mira.Convoy[K].Post;
        if(Fort.Night==MiraRoad::Outpost::Date(Time.Year,Time.DayOfYear,Time.Hour)&&Fort.Kill()){
            const bool SavedGarden=Mira.Convoy[K].Pharmacy.Plot.EndRaid(true);
            if(SavedGarden)MiraSay(Fort.Active()?TEXT("Ogród ocalał! Druga fala pod domem."):TEXT("Ogród i osada ocalały. Odbierz nagrodę w Obronie ogrodu."));
            else MiraSay(Fort.Active()?TEXT("Pierwsza fala odparta. Wracaj pod dom!"):TEXT("Osada ocalała. Sprawdź Wartę na stronie 27."));
        }
        return;
    }
}
bool ASurvivalCharacter::MiraTrapMove(ASurvivalBrood* Enemy,float Dt){
    if(!Valley.IsValid())return false;
    for(int K=0;K<10;++K){
        const auto& G=Mira.Convoy[K].Pharmacy.Plot;
        if(!G.Siege||!Hamlets[K].IsValid()||Hamlets[K]->Raider.Get()!=Enemy)continue;
        auto* Move=Enemy->GetCharacterMovement();
        if(G.Kind==2&&G.DelayMs>0){
            Move->StopMovementImmediately();
            Enemy->Brain.decide(Dt,0.f,0.f,false);
            Enemy->PoseLegs(Dt);return true;
        }
        const bool Following=G.LurePhase==1||G.LurePhase==2;
        const bool Smashing=G.SideStep==4;
        if(G.Trap!=1||(!Following&&!Smashing&&FMath::Abs(G.SideStep)!=1)||Enemy->Brain.Telegraph||Enemy->Brain.Stunned)return false;
        const auto Gate=G.Gate();
        const auto TrailPoint=G.LurePoint();
        const auto Goal=HamletPoint(Valley->ValleyOrigin,Following?MiraRoad::At(K,TrailPoint.X,TrailPoint.Y):Smashing?MiraRoad::At(K,475,125):MiraRoad::At(K,Gate.X+510*G.SideStep,Gate.Y-100));
        const auto Dir=(Goal-Enemy->GetActorLocation()).GetSafeNormal2D();
        Enemy->SetActorRotation(Dir.Rotation());
        if(Smashing&&FVector::Dist2D(Goal,Enemy->GetActorLocation())<=120.){
            Move->StopMovementImmediately();Enemy->PoseLegs(Dt);return true;
        }
        Move->MaxWalkSpeed=Enemy->Wounds.pace()*Enemy->Brain.speed(500.f);
        Enemy->AddMovementInput(Dir,1.f,true);
        Enemy->PoseLegs(Dt);return true;
    }
    return false;
}
void ASurvivalCharacter::MiraMigration(float Dt){
    const FVector Origin=Valley->ValleyOrigin,Viewer=GetActorLocation();
    const double Elapsed=MigrationFraction+FMath::Clamp(double(Dt),0.,1.)*1000.;
    const int Delta=FMath::FloorToInt(Elapsed);MigrationFraction=Elapsed-Delta;
    const auto Time=WildClock.IsValid()?WildClock->GetClimate():FSurvivalClimateView{};
    const int LureDay=WildClock.IsValid()?1+MiraRoad::Outpost::Date(Time.Year,Time.DayOfYear,Time.Hour):0;
    const int NightId=DzEco::night(Time.Hour)?FMath::Max(0,LureDay-1):0;
    TArray<FVector> Threats;
    for(const auto& Ref:WildActors)if(const auto* Beast=Ref.Get()){
        if(Beast->Brain.Health>0)Threats.Add(Beast->GetActorLocation());
    }
    if(DuelTarget.IsValid()&&DuelTarget->Brain.Health>0)Threats.AddUnique(DuelTarget->GetActorLocation());
    for(int K=0;K<10;++K){
        auto& H=Hamlets[K];
        const FVector Site=HamletPoint(Origin,MiraRoad::At(K,0,0));
        const double Range=FVector::Dist2D(Viewer,Site);
        auto& Ms=Mira.RoadMs[K];
        auto& J=Mira.Convoy[K];
        const int Step=Mira.After[K].Step;
        if(J.Clinic)J.Pharmacy.Tick(Delta);
        const int Prior=ConvoyAlert[K];
        ConvoyAlert[K]=J.Moving()?1:0;
        auto& Fort=J.Post;
        const auto HomePoint=HamletPoint(Origin,MiraRoad::Goal(K,Step));
        const double HomeRange=FVector::Dist2D(Viewer,HomePoint);
        auto& Garden=J.Pharmacy.Plot;
        Garden.FadeLures(LureDay);
        const auto Gate=Garden.Gate();
        const auto GardenPoint=HamletPoint(Origin,MiraRoad::At(K,Gate.X,Gate.Y));
        const double GardenRange=FVector::Dist2D(Viewer,GardenPoint);
        const double RaidRange=Garden.Siege?FMath::Min(HomeRange,GardenRange):HomeRange;
        if(Delta>0&&WildClock.IsValid()&&Fort.Active()&&Fort.Night!=NightId){
            Garden.EndRaid(false);Fort.Dawn();
            if(H.IsValid())H->Raider.Reset();
        }
        if(Delta>0&&Fort.Active()&&RaidRange>2500.&&H.IsValid()&&H->Raider.IsValid()){
            if(Garden.Siege){Garden.HiddenTrap=0;Garden.AttackBeds(Garden.Durability()+Garden.FenceMax()+10000,false);Garden.EndRaid(false);}
            Fort.Hit(Fort.Strength);H->Raider.Reset();
            MiraSay(TEXT("Warta opuszczona. Osada splądrowana."));
        }
        if(Range>11500.&&H.IsValid()){H->Destroy();H.Reset();}
        if(!H.IsValid()&&Range<9600.){
            FActorSpawnParameters Args;Args.Owner=this;Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            H=GetWorld()->SpawnActor<AMiraHamlet>(Site,FRotator::ZeroRotator,Args);
            if(H.IsValid())H->Open(K,Origin);
        }
        auto& Medic=J.Medic;
        auto& HerbTrip=J.Pharmacy.Trail;
        if((HerbTrip.Hero||Medic.Evacuating||Fort.Evac>=0)&&Delta>0){
            const bool Worker=Medic.Evacuating||HerbTrip.Hero;
            auto& Patient=HerbTrip.Hero?HerbTrip.Body:Medic.Evacuating?Medic.Body:Fort.Crew[Fort.Evac];
            const auto Previous=HerbTrip.Hero?HerbTrip.Site():Medic.Site();
            const FVector Last=Worker?HamletPoint(Origin,MiraRoad::At(K,Previous.X,Previous.Y)):
                HomePoint+FVector(Patient.X,Patient.Y,0);
            const FVector PrevLocal=Last-Origin;
            const FVector Lift(0,0,94);
            const FVector From=Origin+FVector(PrevLocal.X,PrevLocal.Y,DzValley::SurfaceZ(PrevLocal.X,PrevLocal.Y))+Lift;
            const FCollisionQueryParams Query(SCENE_QUERY_STAT(MiraGuardCarry),false,this);
            bool Safe=false;
            if(Mira.Stretcher&&Patient.Bleed&&H.IsValid()&&Vitals&&Vitals->GetVitals().Health>0&&!bClimbing&&
               HomeRange<(Worker?4300.:4000.)&&FVector::Dist2D(From,Viewer)<240.&&FMath::Abs(From.Z-Viewer.Z)<155.){
                for(int Turn:{180,90,-90,0}){
                    const FVector Local=Viewer-Origin+FRotator(0,GetActorRotation().Yaw+Turn,0).Vector()*78.;
                    const FVector To=Origin+FVector(Local.X,Local.Y,DzValley::SurfaceZ(Local.X,Local.Y))+Lift;
                    if(FMath::Abs(To.Z-Viewer.Z)>130.||
                       GetWorld()->SweepTestByChannel(From,To,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28.f,77.f),Query))continue;
                    const FVector Offset=To-HomePoint;
                    if(Worker){
                        if(Offset.Size2D()>4180.)continue;
                        const FVector D=To-Site;
                        const double Angle=MiraRoad::Sites[K].Angle*UE_PI/180.;
                        const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
                        const MiraRoad::XY Next{D.X*C+D.Y*S,D.Y*C-D.X*S};
                        if(HerbTrip.Hero)HerbTrip.Move(Next);else Medic.Move(Next);
                    }else{
                        Patient.X=FMath::RoundToInt(Offset.X);Patient.Y=FMath::RoundToInt(Offset.Y);
                    }
                    Safe=true;break;
                }
            }
            if(!Safe&&HerbTrip.Hero){HerbTrip.Hero=false;MiraSay(TEXT("Zielarz został w ostatnim bezpiecznym miejscu."));}
            else if(!Safe&&Worker){Medic.Evacuating=false;MiraSay(TEXT("Medyk został w ostatnim bezpiecznym miejscu."));}
            else if(!Safe){Fort.Evac=-1;MiraSay(TEXT("Strażnik pozostał w ostatnim wolnym miejscu przy osadzie."));}
        }
        if(Medic.Carrier>=0&&(!H.IsValid()||!Fort.Ready(Medic.Carrier)||!Wildlife||HomeRange>=9600.||
            !H->Watchmen[Medic.Carrier].IsValid()))Medic.Carrier=-1;
        if(HerbTrip.Carrier>=0&&(!H.IsValid()||!Fort.Ready(HerbTrip.Carrier)||!Wildlife||HomeRange>=9600.||
            !H->Watchmen[HerbTrip.Carrier].IsValid()))HerbTrip.Carrier=-1;
        if(J.TickHerbalist(Delta))
            MiraSay(FString::Printf(TEXT("%s   •   Zielarz zmarł. Sprawdź Trop w lecznicy na str. 27."),UTF8_TO_TCHAR(DzHabitat::Names[K])));
        if(Medic.Tick(Delta)){
            MiraSay(FString::Printf(TEXT("%s   •   Medyk zmarł. Sprawdź Żałobę przy lecznicy."),UTF8_TO_TCHAR(DzHabitat::Names[K])));
        }
        if(H.IsValid())H->DispatchMedic(J,Step,Delta);
        else J.Medic.Load=-1;
        if(Delta>0&&H.IsValid()&&Medic.Active()&&H->FieldWorker.IsValid()){
            const auto P=Medic.Site();
            const auto Chest=HamletPoint(Origin,MiraRoad::At(K,P.X,P.Y))+FVector(0,0,90);
            const auto Visible=[&](FVector Point){
                return !GetWorld()->LineTraceTestByObjectType(Chest,Point,FCollisionObjectQueryParams(ECC_WorldStatic));
            };
            bool Shield=false;
            for(int I=0;I<2;++I)if(Medic.Assigned(I)&&Fort.Ready(I)&&H->Watchmen[I].IsValid()){
                const auto GuardPoint=H->Watchmen[I]->GetActorLocation()+FVector(0,0,90);
                if(FVector::Dist(Chest,GuardPoint)<=400.&&Visible(GuardPoint))Shield=true;
            }
            if(Shield&&Medic.Load>=0&&MiraRoad::Gap(J.Casualty(Medic.Load,K,Step),MiraRoad::Infirmary)>365.)Medic.Covered=1;
            if(!Medic.Body.Rest&&MiraRoad::Gap(P,MiraRoad::Infirmary)>365.){
                for(const auto& Enemy:Threats)if(FVector::Dist(Chest,Enemy)<220.&&Visible(Enemy)){
                    if(Medic.Hit(Shield))MiraSay(TEXT("Medyk upadł! Masz 60 s na opatrunek. Sprawdź Ochronę na str. 27."));
                    break;
                }
            }
        }
        if(Delta>0&&J.Clinic&&H.IsValid()&&H->MedicReady()){
            const auto Ward=HamletPoint(Origin,MiraRoad::At(K,MiraRoad::Infirmary.X,MiraRoad::Infirmary.Y))-HomePoint;
            const int Saved=J.TreatAtWard({Ward.X,Ward.Y},Delta);
            if(Saved==7){
                Medic.Handover(6);
                MiraSay(TEXT("Zielarz uratowany. Sprawdź zakładkę Na ratunek w lecznicy."));
            }
            else if(Saved==6)MiraSay(TEXT("Uzdrowiciel uratował medyka. Medyk wraca do służby."));
            else if(Saved>=3)MiraSay(Medic.Handover(Saved)?TEXT("Medyk dostarczył strażnika. Uzdrowiciel zatamował krwawienie."):TEXT("Uzdrowiciel uratował strażnika. Sprawdź Ratunek przy domu."));
            else if(Saved>=0)MiraSay(J.Medic.Handover(Saved)?TEXT("Medyk dostarczył mieszkańca. Uzdrowiciel zatamował krwawienie."):TEXT("Uzdrowiciel zatamował krwawienie. Rodzina może ruszyć, gdy wszyscy będą zdrowi."));
            if(Saved>=0&&!J.Pharmacy.Available())MiraSay(TEXT("Zużyto ostatnią porcję. Uzupełnij zapasy lecznicy na str. 27."));
        }
        for(int I=0;I<3;++I)if(Fort.TickGuard(I,J.Medic.Elapsed(I+3,Delta))){
            Garden.Cover&=~(1<<I);
            Medic.Cover&=~(1<<I);
            J.Pharmacy.Trail.Cover&=~(1<<I);
            MiraSay(FString::Printf(TEXT("Strażnik poległ. %s   •   Odwet na str. 27."),UTF8_TO_TCHAR(DzHabitat::Names[K])));
        }
        if(J.Carried>=0&&Delta>0){
            const int I=J.Carried;
            const auto Old=J.Get(I);
            const auto PriorGround=HamletPoint(Origin,MiraRoad::At(K,Old.X,Old.Y));
            const FCollisionQueryParams LiftQuery(SCENE_QUERY_STAT(MiraCarry),false,this);
            const double Angle=MiraRoad::Sites[K].Angle*UE_PI/180.;
            const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
            bool Safe=false;
            if(H.IsValid()&&Vitals&&Vitals->GetVitals().Health>0&&!bClimbing&&
               FVector::Dist2D(PriorGround,Viewer)<240.&&FMath::Abs(PriorGround.Z+90.-Viewer.Z)<155.){
                for(int Turn:{180,90,-90,0}){
                    const FVector D=Viewer-Site+FRotator(0,GetActorRotation().Yaw+Turn,0).Vector()*78.;
                    const MiraRoad::XY Next{D.X*C+D.Y*S,D.Y*C-D.X*S};
                    if(!MiraRoad::InLane(Next))continue;
                    bool Occupied=false;
                    for(int N=0;N<MiraRoad::People;++N)
                        if(N!=I&&J.Bleed[N]>=0&&MiraRoad::Gap(Next,J.Get(N))<60.)Occupied=true;
                    if(Occupied)continue;
                    const auto Ground=HamletPoint(Origin,MiraRoad::At(K,Next.X,Next.Y));
                    const FVector Up(0,0,94);
                    if(FMath::Abs(Ground.Z+90.-Viewer.Z)>130.||
                       GetWorld()->SweepTestByChannel(PriorGround+Up,Ground+Up,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28.f,77.f),LiftQuery))continue;
                    J.Put(I,Next);Safe=true;break;
                }
            }
            if(!Safe){
                J.Carried=-1;
                MiraSay(TEXT("Ranny pozostał w ostatnim wolnym miejscu na trakcie."));
            }
        }
        const bool AlreadyRaided=J.Raid!=0;
        const int Deaths=J.Lost();
        const int Patient=J.Urgent();
        if(J.Moving()&&Delta>0){
            // Only sustained, unobstructed contact can wound a healthy villager.
            int Target=-1;
            double Closest=475.;
            for(int I=0;I<MiraRoad::People;++I){
                if(J.Bleed[I])continue;
                const auto P=HamletPoint(Origin,MiraRoad::Position(J,K,Step,Ms,I));
                for(const auto& Beast:Threats){
                    const double Gap=FVector::Dist2D(P,Beast);
                    if(Gap>=Closest||FMath::Abs(P.Z+80.-Beast.Z)>170.)continue;
                    if(GetWorld()->LineTraceTestByObjectType(P+FVector(0,0,85),Beast,FCollisionObjectQueryParams(ECC_WorldStatic)))continue;
                    Target=I;Closest=Gap;
                }
            }
            J.Risk(Delta,Target,Mira.Stretcher!=0);
            if(J.Lost()>Deaths){
                if(J.Lost()==MiraRoad::People)Ms=MiraRoad::EndMs;
                MiraSay(J.Lost()==3?TEXT("Nikt nie przeżył. Eskorta i obrona przepadły."):TEXT("Ktoś z rodziny zmarł. Przy starym domu stanie krzyż."));
            }else if(Patient<0&&J.Urgent()>=0){
                MiraSay(TEXT("Ranny! Masz 45 s. Podejdź na 3 m, otwórz Eskortę (str. 27), wybierz biom i wciśnij V."));
            }
        }
        if(J.Medic.Load>=0&&J.Remaining(J.Medic.Load)<=0)J.Medic.Load=-1;
        if(!H.IsValid())continue;
        if(!J.Stage&&MiraRoad::Direction(Step)&&Ms<MiraRoad::EndMs&&Delta>0&&
            FVector::Dist2D(Viewer,HamletPoint(Origin,MiraRoad::Party(K,Step,Ms)))<800.){
            J.Begin(Step,Ms);
            MiraSay(TEXT("Eskorta rozpoczęta. Trzymaj się rodziny. Strona 27 w dzienniku."));
        }
        const bool NightWatch=Delta>0&&NightId&&J.Inhabited()&&Ms==MiraRoad::EndMs;
        if(NightWatch&&(HomeRange<=1050.||(Garden.Level&&!Garden.Ruined()&&GardenRange<=1050.))&&Wildlife&&Vitals&&Vitals->GetVitals().Health>0&&Fort.Start(NightId)){
            H->Raider.Reset();
            if(Garden.BeginRaid())MiraSay(TEXT("Nocny napad na ogród! Broń grządek przy lecznicy."));
            else MiraSay(Fort.Ready(2)?TEXT("Strażnik odparł pierwszą falę! Druga idzie traktem."):TEXT("Nocny napad! Zostań przy domu i odeprzyj dwie fale."));
        }
        if(NightWatch&&Fort.Active()){
            Fort.Warning=FMath::Max(0,Fort.Warning-Delta);
            if(auto* Victim=H->Raider.Get()){
                const int DotDamage=Garden.PoisonTick(Delta);
                if(DotDamage){
                    const int Id=WildActors.IndexOfByPredicate([Victim](const auto& Ref){return Ref.Get()==Victim;});
                    if(MiraSettlementHit(K,Id,GardenPoint,-1,DotDamage))
                        MiraSay(Fort.Active()?TEXT("Jad zabił bestię! Wracaj pod dom."):TEXT("Jad zabił bestię. Osada ocalała."));
                }
            }
            if(auto* Enemy=H->Raider.Get()){
                const auto Beast=Enemy->GetActorLocation();
                const bool CloseToBeds=FVector::Dist2D(Beast,GardenPoint)<=700.;
                bool Circling=false;
                if(Garden.Siege&&Garden.Trap==1&&Enemy->Brain.Health>0){
                    if(CloseToBeds&&!Garden.LurePhase&&Garden.Attraction()){
                        const int Roll=((Fort.Night%100)*53+K*29+Enemy->Brain.Id*7)%100;
                        if(Garden.Scent(Roll,K,LureDay))MiraSay(Garden.Decoy?TEXT("Bestia ruszyła na atrapę!"):TEXT("Bestia poczuła przynętę!"));
                        else if(Garden.LurePhase==3)MiraSay(TEXT("Bestia rozpoznała podstęp! Zmień lub ulepsz wabik."));
                    }
                    if(Garden.LurePhase==1||Garden.LurePhase==2){
                        const auto P=Garden.LurePoint();
                        const auto TargetPoint=HamletPoint(Origin,MiraRoad::At(K,P.X,P.Y));
                        const bool Arrived=FVector::Dist2D(Beast,TargetPoint)<105.&&
                            !GetWorld()->LineTraceTestByObjectType(Beast,TargetPoint+FVector(0,0,45),FCollisionObjectQueryParams(ECC_WorldStatic));
                        Circling=Garden.FollowLure(Delta,Arrived);
                        if(Garden.LurePhase==3)MiraSay(TEXT("Bestia zgubiła trop. Broń grządek!"));
                    }
                }
                if(!Circling&&Garden.Siege&&Garden.Trap==1&&(CloseToBeds||FMath::Abs(Garden.SideStep)==1||Garden.SideStep==4)){
                    const int BeforeTurn=Garden.SideStep;
                    const int Seed=(Fort.Night%100)*37+K*17+Enemy->Brain.Id*13;
                    const int Flank=BeforeTurn?BeforeTurn:(Seed%2?1:-1);
                    const auto Corner=HamletPoint(Origin,MiraRoad::At(K,Gate.X+510*Flank,Gate.Y-100));
                    Circling=Garden.Avoid(Delta,Seed%100,Flank,FVector::Dist2D(Beast,Corner)<95.);
                    if(Garden.SideStep==4){
                        if(!BeforeTurn)MiraSay(TEXT("Bestia rozpoznała pułapkę! Przerwij niszczenie."));
                        const auto Device=HamletPoint(Origin,MiraRoad::At(K,475,125));
                        const bool InReach=FVector::Dist2D(Beast,Device)<=145.&&!Enemy->Brain.Stunned&&!Enemy->Brain.Telegraph&&
                            !GetWorld()->LineTraceTestByObjectType(Beast,Device+FVector(0,0,45),FCollisionObjectQueryParams(ECC_WorldStatic));
                        if(Garden.Sabotage(Delta,InReach))MiraSay(TEXT("Bestia rozszarpała pułapkę. Broń grządek!"));
                    }
                    else if(!BeforeTurn&&Circling)MiraSay(TEXT("Bestia obchodzi pułapkę! Przetnij jej drogę."));
                    if(BeforeTurn!=2&&Garden.SideStep==2)MiraSay(TEXT("Bestia ominęła pułapkę. Broń ogrodu!"));
                }
                if(!CloseToBeds&&Garden.Kind==2)Garden.DelayMs=FMath::Max(0,Garden.DelayMs-Delta);
                if(Enemy->Brain.Health>0&&Garden.Siege&&!Garden.Ruined()&&CloseToBeds&&!Circling){
                    bool Protected=false;
                    for(int I=0;I<2;++I)if(I!=H->Responder&&Garden.Assigned(I)&&Fort.Ready(I)&&H->Watchmen[I].IsValid()){
                        const auto Guard=H->Watchmen[I]->GetActorLocation();
                        if(FVector::Dist2D(Guard,GardenPoint)<=450.&&
                           !GetWorld()->LineTraceTestByObjectType(Guard+FVector(0,0,90),Beast,FCollisionObjectQueryParams(ECC_WorldStatic)))Protected=true;
                    }
                    const bool Armed=Garden.Trap==1&&Garden.SideStep!=2,Standing=Garden.Fence>0;
                    const bool Lost=Garden.AttackBeds(Delta,Protected);
                    if(Armed){
                        if(Garden.Kind==1||Garden.Kind==3){
                            H->TrapFlash=Garden.Kind==3?.85f:.45f;
                            H->TrapLight->SetLightColor(Garden.Kind==3?FLinearColor(1.f,.14f,.02f):FLinearColor(.15f,.95f,.23f));
                            H->TrapLight->SetWorldLocation(Beast+FVector(0,0,45));
                        }
                        const int Slot=WildActors.IndexOfByPredicate([Enemy](const auto& Ref){return Ref.Get()==Enemy;});
                        if(MiraSettlementHit(K,Slot,GardenPoint,-1,Garden.Impact()))
                            MiraSay(Fort.Active()?TEXT("Pułapka zabiła bestię! Wracaj pod dom."):TEXT("Pułapka zabiła bestię! Osada ocalała."));
                        else MiraSay(Garden.Kind==1?TEXT("Jad działa przez 5 sekund."):Garden.Kind==2?TEXT("Sidła trzymają bestię przez 10 sekund."):
                            Garden.Kind==3?TEXT("Ogień uderzył w bestię! 3 sekundy osłony."):TEXT("Kolce! Masz 6 sekund osłony."));
                    }
                    if(Standing&&!Garden.Fence)MiraSay(TEXT("Ogrodzenie pękło! Broń grządek."));
                    if(Lost)MiraSay(TEXT("Bestia stratowała ogród! Po napadzie odbuduj grządki przy lecznicy."));
                }
                if(H->Raider.Get()==Enemy&&Enemy->Brain.Health>0&&(!Garden.Siege||Garden.Ruined())&&FVector::Dist2D(Beast,HomePoint)<=900.&&Fort.Hit(Delta)){
                    Garden.EndRaid(false);H->Raider.Reset();
                    MiraSay(TEXT("Potwory splądrowały osadę. Napraw wyłom na stronie 27."));
                }
            }
        }
        const bool Assault=NightWatch&&Fort.Active()&&!Fort.Warning&&!H->Raider.IsValid()&&(HomeRange<=1200.||(Garden.Siege&&GardenRange<=1200.));
        const bool Escort=J.Stage==1&&!J.Raid&&J.Moving()&&J.Urgent()<0&&Ms>=4200+K%4*650;
        // Reserve only a real local animal. Retries after load never grant credit for a missing actor.
        H->RaidRetryMs=FMath::Max(0,H->RaidRetryMs-Delta);
        if(Delta>0&&!H->RaidRetryMs&&(Assault||Escort)&&
           Wildlife&&WildGroup.count==0&&!DuelTarget.IsValid()&&Vitals&&Vitals->GetVitals().Health>0&&
           !MenuVisible&&!bInventoryOpen&&!bBuildMode&&!bClimbing&&Attack.Mode==DzCombat::Phase::Idle){
            const bool GardenAttack=Assault&&Garden.Siege;
            const auto Lead=GardenAttack?Gate:Assault?MiraRoad::XY{double(MiraRoad::Direction(Step)*MiraRoad::Span),0}:J.Get(J.Leader());
            const auto Anchor=HamletPoint(Origin,MiraRoad::At(K,Lead.X,Lead.Y));
            if(GardenAttack||FVector::Dist2D(Viewer,Anchor)<=1200.){
                H->RaidRetryMs=800;
                int Slot=-1;
                for(int N=0;N<DzHabitat::Groups&&Slot<0;++N){
                    const int Den=Wildlife->patrols[K][(4+N)%DzHabitat::Groups];
                    if(Den<0)continue;
                    for(int I=Den*DzEco::Slots;I<Den*DzEco::Slots+Wildlife->dens[Den].count;++I){
                        const auto& A=Wildlife->animals[I];
                        if(WildActors.IsValidIndex(I)&&!WildActors[I].IsValid()&&Wildlife->ready(I)&&A.prey<0&&
                           FVector::Dist2D(Viewer,WildSite(A.pos))>3200.){Slot=I;break;}
                    }
                }
                if(Slot>=0)for(int Offset:{320,-320,40,-160}){
                    const auto P=GardenAttack?MiraRoad::At(K,Gate.X+Offset,-165.):Assault?MiraRoad::At(K,Lead.X-(645+Offset)*MiraRoad::Direction(Step),-126.):
                        MiraRoad::At(K,Lead.X+Offset*MiraRoad::Direction(Step),-435.);
                    const FVector Ambush=HamletPoint(Origin,P)+FVector(0,0,90);
                    const double Gap=FVector::Dist2D(Viewer,Ambush);
                    if(Gap<330.||Gap>(GardenAttack?4000.:1500.)||GetWorld()->OverlapBlockingTestByChannel(Ambush,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(48.f,84.f)))continue;
                    auto& A=Wildlife->animals[Slot];
                    const auto Home=A.pos;
                    A.pos={float(P.X),float(P.Y)};
                    auto* Hunter=CreateWildActor(Slot);
                    if(Hunter)EngageWild(Slot);
                    if(Hunter&&WildGroup.find(Slot)>=0){
                        if(Assault){
                            H->Raider=Hunter;
                            MiraSay(GardenAttack?TEXT("Bestia przy grządkach! Odciągnij ją na ponad 7 m lub zabij."):TEXT("Napastnik przy domu! Pokonaj go, zanim obrona padnie."));
                            break;
                        }
                        J.Raid=1;Threats.Add(Hunter->GetActorLocation());
                        MiraSay(TEXT("Zasadzka! Odciągnij bestię od rodziny. Rannych opatrz na str. 27."));
                        break;
                    }
                    if(Hunter)Hunter->Destroy();
                    WildActors[Slot].Reset();A.pos=Home;
                }
            }
        }
        const int Before=J.Stage;
        if(!Delta)H->ResetRoute();
        H->Guide(J,Step,Ms,Delta,Viewer,Threats,ConvoyAlert[K]);
        if(Before!=J.Stage)MiraSay(J.Stage==3?TEXT("Rodzina dotarła. Odbierz nagrodę na stronie 27."):TEXT("Zapasy zabrane. Odprowadź rodzinę z powrotem."));
        else if(Prior!=ConvoyAlert[K]&&Delta>0){
            if(ConvoyAlert[K]==2&&AlreadyRaided==bool(J.Raid)&&J.Urgent()<0)MiraSay(TEXT("Bestia przy mieszkańcach! Odciągnij ją lub pokonaj."));
            if(ConvoyAlert[K]==1)MiraSay(TEXT("Rodzina czeka. Wróć na odległość 12 m."));
        }
        if(Delta>0&&J.Clinic&&J.Pharmacy.Hired&&H->Herbalist.IsValid()){
            const int PriorTask=J.Pharmacy.Trail.Task;
            const bool Standing=HerbTrip.Body.Health>0;
            H->GuideHerbalist(J,Step,Delta,Viewer,Threats);
            if(Standing&&HerbTrip.Body.Bleed)MiraSay(TEXT("Zielarz krwawi! Lecznica → Na ratunek. Masz 60 s na pomoc."));
            if(!PriorTask&&J.Pharmacy.Trail.Task==1)MiraSay(TEXT("Zielarz wrócił z ziołami. Odbierz nagrodę w zakładce Wyprawa."));
        }
        H->Refresh(Step,Ms,Viewer,Dt,J,ConvoyAlert[K]==2,Mira.Stretcher!=0);
        if(Delta>0&&(J.Inhabited()||Fort.Guards)&&HomeRange<9600.&&Wildlife&&(Fort.Guards||Fort.Fort==3))
            MiraPatrol(K,Delta);
    }
}

#include "MiraPatrol.inl"
#include "MiraFieldMedic.inl"
