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
    const int Mode=M.Load>=0?6:Id;
    if(Mode!=MedicMode){MedicMode=Mode;MedicPlan=0;}
    const XY Goal=Mode==6||Id<0?XY{740,20}:J.Casualty(Id,Biome,Step);
    const bool Wide=J.Inhabited()||!InLane(From);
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
        MedicWaypoint=Detour(From,Approach,Clear,true);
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
    auto* Patient=M.Load<3?Residents[M.Load].Get():Patients[M.Load-3].Get();
    if(IsValid(Patient)){
        const FRotator Pose(0,Yaw,90);
        Patient->SetActorLocationAndRotation(Site+FVector(0,0,168)-Pose.RotateVector(FVector(0,0,90)),Pose);
    }
}
