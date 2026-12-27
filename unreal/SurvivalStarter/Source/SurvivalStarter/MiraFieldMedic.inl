// Only the first expedition requires the player. Repeat trips need a nearby guard.
void AMiraHamlet::GuideHerbalist(MiraRoad::Journey& J,int Step,int Delta,FVector Viewer,const TArray<FVector>& Threats){
    using namespace MiraRoad;
    auto& Store=J.Pharmacy;
    auto& T=Store.Trail;
    const auto WorldPoint=[&](XY P){return HamletPoint(Base,At(Biome,P.X,P.Y));};
    const FVector Up(0,0,90);
    const auto Visible=[&](FVector A,FVector B){
        return !GetWorld()->LineTraceTestByObjectType(A,B,FCollisionObjectQueryParams(ECC_WorldStatic));
    };
    const auto Start=WorldPoint(Store.Position())+Up;
    bool Staffed=false,Close=false;
    for(int I=0;I<2;++I){
        if((Store.Plot.Siege&&Store.Plot.Assigned(I))||!T.Assigned(I)||!J.Post.Ready(I)||!Watchmen[I].IsValid()||J.Medic.Carrier==I)continue;
        if(J.Medic.Assigned(I)&&(J.Medic.Load>=0||J.Dispatch(Biome,Step)>=0))continue;
        Staffed=true;
        const auto Point=Watchmen[I]->GetActorLocation()+Up;
        if(FVector::Dist(Point,Start)<750.&&Visible(Start,Point))Close=true;
    }
    if(!T.Phase&&T.Task==2&&Staffed&&!J.Post.Active())T.Start(Store.Position(),true,Store.Doses);
    if(!T.Phase||T.Body.Bleed)return;
    if(T.Task==2&&!Staffed)T.Recall();
    const auto From=T.Site();
    bool Safe=true;
    for(const auto& Enemy:Threats){
        const double Distance=FVector::Dist(Enemy,Start);
        if(Distance>=510.||!Visible(Start,Enemy))continue;
        Safe=false;
        if(Distance<=220.&&Gap(From,Infirmary)>365.){
            if(T.Hit(Close))return;
            break;
        }
    }
    // If the last guard falls on a repeat return, do not strand the herbalist.
    const bool Together=(T.Task==2&&(Close||!Staffed))||FVector::Dist(Viewer,Start)<=900.;
    T.Halt=!Safe?1:!Together?2:0;
    if(T.Phase==2){T.Gather(Biome,Delta,Safe&&Together);return;}
    if(T.Phase!=4&&(!Safe||!Together))return;
    if(HerbPhase!=T.Phase){HerbPhase=T.Phase;HerbPlan=0;}
    const bool Out=T.Phase==1;
    const XY Goal=Out?T.Bed(Biome):Store.Garden();
    if(Gap(From,Goal)<(Out?95.:20.)&&Visible(Start,WorldPoint(Goal)+Up)){
        if(Out)T.Phase=2;
        else T.Finish(Store.Doses);
        HerbPlan=0;return;
    }
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(MiraHerbTrip),false);
    auto Clear=[&](XY A,XY B){
        if(B.X< -700.||B.X>1550.||B.Y< -400.||B.Y>3300.)return false;
        const auto U=WorldPoint(A),V=WorldPoint(B);
        if(FMath::Abs(U.Z-V.Z)>28.+.4*Gap(A,B))return false;
        return !GetWorld()->SweepTestByChannel(U+Up,V+Up,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(24.f,72.f),Query);
    };
    HerbPlan-=Delta;
    if(HerbPlan<=0){
        // The long axis of the road search is X. Herb beds lie along local Y.
        const auto Swap=[](XY P){return XY{P.Y,P.X};};
        HerbWaypoint=Swap(Detour(Swap(From),Swap(Goal),[&](XY A,XY B){return Clear(Swap(A),Swap(B));},true));
        HerbPlan=650;
        if(Out&&Gap(From,HerbWaypoint)<.2)T.Patch=(T.Patch+1)%3;
    }
    const double Distance=Gap(From,HerbWaypoint);
    if(Distance<.2)return;
    const double F=FMath::Min(1.,FMath::Min(Delta,100)*.185/Distance);
    const XY Next{From.X+(HerbWaypoint.X-From.X)*F,From.Y+(HerbWaypoint.Y-From.Y)*F};
    if(!Clear(From,Next)){HerbPlan=0;return;}
    T.Move(Next);
    if(F>=1.)HerbPlan=0;
}

// Align the long axis of the search grid with the patient or the return trip.
template<class Passable>
static MiraRoad::XY RescuePath(MiraRoad::XY A,MiraRoad::XY B,Passable Clear){
    using namespace MiraRoad;
    if(FMath::Abs(A.X-B.X)>=FMath::Abs(A.Y-B.Y))return Detour(A,B,Clear,true);
    const auto Flip=[](XY P){return XY{P.Y,P.X};};
    return Flip(Detour(Flip(A),Flip(B),[&](XY U,XY V){return Clear(Flip(U),Flip(V));},true));
}

// The medic has a separate litter so the player can evacuate a second casualty.
void AMiraHamlet::DispatchMedic(MiraRoad::Journey& J,int Step,int Delta){
    using namespace MiraRoad;
    auto& M=J.Medic;
    if(!M.Active()||!J.Clinic||!MedicReady()||!FieldWorker.IsValid()||Delta<=0)return;
    if(M.Load>=0&&J.Remaining(M.Load)<=0)M.Load=-1;
    const auto WorldPoint=[&](XY P){return HamletPoint(Base,At(Biome,P.X,P.Y));};
    const XY From=M.Site();
    RetryMs=FMath::Max(0,RetryMs-Delta);
    MedicPlan-=Delta;
    const int Id=M.Load>=0?M.Load:J.Dispatch(Biome,Step,RetryMs?Skipped:-1);
    const int Mode=M.Load>=0?7:Id;
    if(Mode!=MedicMode){MedicMode=Mode;MedicPlan=0;}
    const XY Goal=Mode==7||Id<0?XY{740,20}:J.Casualty(Id,Biome,Step);
    const bool Wide=Id==6||J.Inhabited()||!InLane(From)||!InLane(Goal);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(MiraMedic),false);
    const auto Capsule=FCollisionShape::MakeCapsule(26.f,76.f);
    auto Clear=[&](XY A,XY B){
        if(!Wide&&!InLane(B))return false;
        if(Wide&&Gap(B,{double(Direction(Step)*Span),0})>4180.)return false;
        const FVector Start=WorldPoint(A),End=WorldPoint(B),Up(0,0,94);
        if(FMath::Abs(Start.Z-End.Z)>30.+.4*Gap(A,B))return false;
        return !GetWorld()->SweepTestByChannel(Start+Up,End+Up,FQuat::Identity,ECC_Pawn,Capsule,Query);
    };
    const auto Reach=[&](XY A){
        const FVector Up(0,0,90);
        return !GetWorld()->LineTraceTestByObjectType(WorldPoint(A)+Up,WorldPoint(Goal)+Up,FCollisionObjectQueryParams(ECC_WorldStatic));
    };
    if(M.Load<0&&Id>=0&&Gap(From,Goal)<=110.&&Reach(From)){
        M.Load=Id;M.Covered=M.Half=0;MedicPlan=0;
        J.Transport(Biome,Step);return;
    }
    if(Gap(From,Goal)<1.)return;
    if(MedicPlan<=0||(!MedicBlocked&&Gap(From,MedicWaypoint)<1.)){
        XY Approach=Goal;
        if(!Clear(Goal,Goal)){
            double Best=1.e9;
            for(int N=0;N<12;++N){
                const double Angle=N*UE_PI/6.;
                const XY P{Goal.X+95.*FMath::Cos(Angle),Goal.Y+95.*FMath::Sin(Angle)};
                if(Gap(From,P)<Best&&Clear(P,P)&&Reach(P)){Best=Gap(From,P);Approach=P;}
            }
        }
        MedicWaypoint=RescuePath(From,Approach,Clear);
        MedicBlocked=Gap(From,MedicWaypoint)<.2;
        MedicPlan=MedicBlocked?600:900;
        if(MedicBlocked&&Id>=0&&M.Load<0){
            Skipped=Id;RetryMs=1500;
        }
    }
    if(MedicBlocked)return;
    const double Distance=Gap(From,MedicWaypoint);
    const double Factor=FMath::Min(1.,FMath::Min(Delta,100)*(M.Load<0?.305:.205)/FMath::Max(.01,Distance));
    const XY Next{From.X+(MedicWaypoint.X-From.X)*Factor,From.Y+(MedicWaypoint.Y-From.Y)*Factor};
    if(!Clear(From,Next)){MedicPlan=0;return;}
    M.Move(Next);J.Transport(Biome,Step);
}

// Replan on pickup and when the next swept step becomes impassable.
void AMiraHamlet::RescueWorker(MiraRoad::Journey& J,int Step,int I,int Delta){
    using namespace MiraRoad;
    auto& M=J.Medic;
    auto& T=J.Pharmacy.Trail;
    int& Carrier=RescueHerb?T.Carrier:M.Carrier;
    const auto PatientSite=[&](){return RescueHerb?T.Site():M.Site();};
    const auto Carry=[&](XY P){
        if(RescueHerb)T.Move(P);else M.Move(P);
        if(Gap(PatientSite(),Infirmary)<=365.)Carrier=-1;
    };
    auto* Guard=Watchmen[I].Get();
    const auto Feet=Guard->GetActorLocation();
    const auto Origin=HamletPoint(Base,At(Biome,0,0));
    const auto D=Feet-Origin;
    const double Angle=Sites[Biome].Angle*UE_PI/180.;
    const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
    const XY From{D.X*C+D.Y*S,D.Y*C-D.X*S};
    const auto WorldPoint=[&](XY P){return HamletPoint(Base,At(Biome,P.X,P.Y));};
    const FVector Up(0,0,92);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(MiraRescue),false);
    auto Clear=[&](XY A,XY B){
        if(Gap(B,{double(Direction(Step)*Span),0})>4180.)return false;
        const auto Start=WorldPoint(A),End=WorldPoint(B);
        if(FMath::Abs(Start.Z-End.Z)>30.+.4*Gap(A,B))return false;
        return !GetWorld()->SweepTestByChannel(Start+Up,End+Up,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(26.f,76.f),Query);
    };
    if(Carrier<0&&Gap(From,PatientSite())<=105.&&
       !GetWorld()->LineTraceTestByObjectType(Feet+Up,WorldPoint(PatientSite())+Up,FCollisionObjectQueryParams(ECC_WorldStatic))){
        if(RescueHerb?J.LiftHerbalist(I):M.TakeByGuard(I,J.Post)){
            Carry(From);RescuePlan=0;
            if(Carrier<0)return;
        }
    }
    const bool Loaded=Carrier==I;
    const XY Goal=Loaded?XY{740,20}:PatientSite();
    RescuePlan-=Delta;
    if(RescuePlan<=0){
        XY Approach=Goal;
        if(!Clear(Goal,Goal)){
            for(int N=0;N<12;++N){
                const double A=N*UE_PI/6.;
                const XY P{Goal.X+90.*FMath::Cos(A),Goal.Y+90.*FMath::Sin(A)};
                if(Clear(P,P)&&!GetWorld()->LineTraceTestByObjectType(WorldPoint(P)+Up,WorldPoint(Goal)+Up,FCollisionObjectQueryParams(ECC_WorldStatic))){
                    Approach=P;break;
                }
            }
        }
        RescueWaypoint=RescuePath(From,Approach,Clear);
        RescuePlan=650;
    }
    const double Distance=Gap(From,RescueWaypoint);
    if(Distance<.2)return;
    const double F=FMath::Min(1.,FMath::Min(Delta,100)*(Loaded?.205:.385)/Distance);
    const XY Next{From.X+(RescueWaypoint.X-From.X)*F,From.Y+(RescueWaypoint.Y-From.Y)*F};
    if(!Clear(From,Next)){RescuePlan=0;return;}
    if(F>=1.)RescuePlan=0;
    const auto To=WorldPoint(Next);
    Guard->StandWatch(To,(To-Feet).Rotation().Yaw,FMath::Min(Delta,100)*.001f,0.);
    if(Loaded)Carry(Next);
}

void AMiraHamlet::ShowMedic(const MiraRoad::Journey& J,float Dt){
    const auto& M=J.Medic;
    if(!M.Job||M.Body.Dead()||!J.Clinic){
        if(FieldWorker.IsValid())FieldWorker->Destroy();
        FieldWorker.Reset();
        for(auto& Part:MedicKit)if(IsValid(Part.Get()))Part->DestroyComponent();
        MedicKit.Reset();return;
    }
    const auto P=M.Site();
    const auto Site=HamletPoint(Base,MiraRoad::At(Biome,P.X,P.Y));
    if(!FieldWorker.IsValid()){
        FActorSpawnParameters Args;Args.Owner=this;Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        FieldWorker=GetWorld()->SpawnActor<AMiraResident>(Site,FRotator(0,MiraRoad::Sites[Biome].Angle,0),Args);
        if(!FieldWorker.IsValid())return;
        FieldWorker->Dress((Biome+7)%10,1);
        MedicPlan=RetryMs=0;
    }
    if(Cube&&MedicKit.IsEmpty()){
        for(int N=0;N<6;++N){
            const bool Pole=N==1||N==2;
            Piece(0,0,0,N>=3?10:Pole?6:55,N==3?36:N==4?23:N==5?6:Pole?232:190,
                N==3?44:N==4?6:N==5?24:Pole?7:4,N==0?TEXT("Cloth"):N>=4?TEXT("Brass"):N==3?TEXT("Leather"):TEXT("Timber"),0,false,true);
            MedicKit.Add(Details.Pop());
        }
    }
    const auto Offset=Site-FieldWorker->GetActorLocation();
    const double Yaw=Offset.Size2D()>.1?Offset.Rotation().Yaw:FieldWorker->GetActorRotation().Yaw;
    if(M.Body.Bleed&&M.Carrier>=0&&Watchmen[M.Carrier].IsValid()){
        const FRotator Facing(0,Watchmen[M.Carrier]->GetActorRotation().Yaw,0);
        const FRotator Pose(0,Facing.Yaw,90);
        FieldWorker->SetActorLocationAndRotation(Site+FVector(0,0,168)-Pose.RotateVector(FVector(0,0,90)),Pose);
        for(int N=0;N<MedicKit.Num();++N){
            MedicKit[N]->SetVisibility(N<3);
            if(N<3)MedicKit[N]->SetWorldLocationAndRotation(Site+Facing.RotateVector(FVector(N==0?0:N==1?-29:29,0,149)),Facing);
        }
        MedicPlan=0;return;
    }
    if(M.Body.Bleed){
        const FRotator Pose(0,Yaw,90);
        FieldWorker->SetActorLocationAndRotation(Site+FVector(0,0,23)-Pose.RotateVector(FVector(0,0,90)),Pose);
        for(auto& Part:MedicKit)Part->SetVisibility(false);
        MedicPlan=0;return;
    }
    FieldWorker->StandWatch(Site,Yaw,Dt,0.);
    const FRotator Facing(0,Yaw,0);
    for(int N=0;N<MedicKit.Num();++N){
        auto* Part=MedicKit[N].Get();
        Part->SetVisibility(N>=3||M.Load>=0);
        const FVector Local=N<3?FVector(N==0?0:N==1?-29:29,0,149):FVector(N==3?-20:-27,0,105);
        Part->SetWorldLocationAndRotation(Site+Facing.RotateVector(Local),Facing);
    }
    if(M.Load<0)return;
    auto* Patient=M.Load==6?Herbalist.Get():M.Load<3?Residents[M.Load].Get():Patients[M.Load-3].Get();
    if(IsValid(Patient)){
        const FRotator Pose(0,Yaw,90);
        Patient->SetActorLocationAndRotation(Site+FVector(0,0,168)-Pose.RotateVector(FVector(0,0,90)),Pose);
    }
}
