// Settlement guards use the resident rig and the existing population slots.
void AMiraResident::StandWatch(FVector Site,double Yaw,float Dt,double Swing){
    const double Distance=FVector::Dist2D(Site,GetActorLocation());
    SetActorLocationAndRotation(Site,FRotator(0,Yaw,0));
    Clock+=Dt;Delay-=Dt;Travelled+=Distance;
    if(Spear.IsValid()&&Tip.IsValid()){
        const double Reach=38.*Swing;
        Spear->SetRelativeLocation(FVector(44.+Reach,26,92));
        Tip->SetRelativeLocation(FVector(128.+Reach,26,105));
    }
    Blend=FMath::Clamp(Blend+(Distance>.01?1.:-1.)*Dt*7.,0.,1.);
    if(Delay>0||Rest.IsEmpty()||Rest.Num()!=Arms.Num())return;
    Delay=1./24.;
    SurvivalMentor::PoseWalker(Figure.Get(),Rest,RestNormals,Positions,Normals,Arms,Travelled,Clock,Blend,Swing*.5,Swing,0.);
}

void AMiraHamlet::Arm(AMiraResident* Person,bool Bow,const MiraRoad::Defender& Gear){
    if(!Person||!Cube)return;
    auto Equip=[&](FVector Size,FVector Local,double Tilt,const TCHAR* Mat){
        Piece(0,0,0,Size.X,Size.Y,Size.Z,Mat,0,false,true);
        auto* Part=Details.Last().Get();
        Part->AttachToComponent(Person->GetRootComponent(),FAttachmentTransformRules::KeepRelativeTransform);
        Part->SetRelativeLocationAndRotation(Local,FRotator(Tilt,0,0));
    };
    if(Gear.Armour){
        Equip({9,40,41},{15,0,107},0,Gear.Armour==2?TEXT("Brass"):TEXT("Leather"));
        for(int Sign:{-1,1})Equip({24,13,12},{0,Sign*22.,133},0,TEXT("Brass"));
    }
    const TCHAR* Finish=Gear.Weapon==2?TEXT("Brass"):Gear.Weapon==1?TEXT("Leather"):TEXT("Timber");
    if(Bow){
        for(int Sign:{-1,1})Equip({4,4,66},{30,-22,105.+Sign*31},Sign*22,Finish);
        Equip({1,1,122},{18,-22,105},0,TEXT("Cloth"));
        Piece(0,0,0,83,3,3,TEXT("Brass"),0,false,true);
        Shaft=Details.Last().Get();Shaft->SetVisibility(false);
    }else{
        Equip({162,4,4},{44,26,92},9,Finish);
        Person->Spear=Details.Last().Get();
        Equip({23,7,7},{128,26,105},9,TEXT("Brass"));
        Person->Tip=Details.Last().Get();
        Equip({8,43,61},{21,-26,97},0,TEXT("Leather"));
    }
}

bool ASurvivalCharacter::MiraSettlementHit(int K,int Id,FVector From,int Index){
    if(!Wildlife)return false;
    auto& Unit=Mira.Convoy[K].Post;
    const bool Bow=Index==2;
    if(!WildActors.IsValidIndex(Id)||Id>=DzEco::Population)return false;
    auto* Enemy=WildActors[Id].Get();
    if(!Enemy||Enemy->Brain.Health<=0)return false;
    const bool Fighting=WildGroup.find(Id)>=0;
    auto& Animal=Wildlife->animals[Id];
    if(!Fighting&&!Animal.live())return false;
    const float Damage=Index<0?float(Mira.Convoy[K].Pharmacy.Plot.SpikeDamage()):float(Unit.Power(Bow)+8*Unit.Crew[Index].Weapon+Enemy->Brain.Level/3);
    const FVector Push=(Enemy->GetActorLocation()-From).GetSafeNormal();
    const bool Dead=Enemy->Brain.wound(Damage,Bow);
    if(!Fighting)Animal.brain=Enemy->Brain;
    if(Index>=0&&Unit.Prove())MiraSay(TEXT("Straż przeszła próbę. Odbierz nagrodę w zakładce Zaciąg."));
    if(!Dead){Enemy->ReactToImpact(Push);return false;}
    MiraNightKill(Id);
    if(Fighting){
        const bool Focused=DuelTarget.Get()==Enemy;
        ReleaseMember(Id,true);
        if(Focused)DuelTarget.Reset();
        RefreshPack();
    }else{
        Wildlife->die(Id,{float(Push.X),float(Push.Y)});
        WildActors[Id].Reset();
    }
    Enemy->Defeat(Push,Damage);
    return true;
}
void ASurvivalCharacter::MiraPatrol(int K,int Delta){
    auto& H=*Hamlets[K].Get();
    auto& Unit=Mira.Convoy[K].Post;
    const auto Origin=Valley->ValleyOrigin;
    const int Side=MiraRoad::Direction(Mira.After[K].Step);
    const double HomeX=Side*MiraRoad::Span;
    const auto Place=[&](double X,double Y){return HamletPoint(Origin,MiraRoad::At(K,X,Y));};
    const FVector Centre=Place(HomeX,0);
    const double Dt=FMath::Min(Delta,100)*.001;
    const FCollisionObjectQueryParams Walls(ECC_WorldStatic);
    const auto Clear=[&](FVector A,FVector B){
        return !GetWorld()->LineTraceTestByObjectType(A,B,Walls);
    };
    auto Strike=[&](int Id,FVector From,int Index){MiraSettlementHit(K,Id,From,Index);};
    // Trace short segments of the ballistic arc. The aim point is fixed when the bow fires.
    if(H.FlightEnd>0&&H.Shaft.IsValid()){
        auto At=[&](double T){return H.ShotStart+H.ShotVelocity*T-FVector(0,0,490*T*T);};
        const double Until=FMath::Min(H.FlightEnd,H.Flight+Dt);
        while(H.Flight<Until){
            const FVector A=At(H.Flight);
            H.Flight=FMath::Min(Until,H.Flight+.016);
            const FVector B=At(H.Flight);
            H.Shaft->SetWorldLocationAndRotation(B,(B-A).Rotation());
            auto* Beast=H.ShotTarget.Get();
            if(!Beast||!Clear(A,B)){H.FlightEnd=0;break;}
            if(FMath::PointDistToSegment(Beast->GetActorLocation(),A,B)<68.){
                const int Id=WildActors.IndexOfByKey(H.ShotTarget);
                Strike(Id,H.ShotStart,2);
                H.FlightEnd=0;break;
            }
        }
        if(H.Flight>=H.FlightEnd){H.FlightEnd=0;H.Shaft->SetVisibility(false);H.ShotTarget.Reset();}
    }
    // A non-combat animal can be represented by an actor for a frame after death.
    auto& Family=Mira.Convoy[K];
    auto& Medic=Family.Medic;
    const FVector PostCentre=Family.Inhabited()?Centre:Place(740,20);
    const auto Point=Medic.Site();
    const FVector Rescue=Place(Point.X,Point.Y);
    // Finish a loaded trip before changing patient. The tower archer stays on watch.
    auto& Trail=Family.Pharmacy.Trail;
    const auto HerbPoint=Trail.Site();
    const FVector Botanist=Place(HerbPoint.X,HerbPoint.Y);
    const bool NeedMedic=Medic.Body.Bleed&&!Medic.Evacuating&&H.FieldWorker.IsValid()&&
        MiraRoad::Gap(Point,MiraRoad::Infirmary)>365.;
    const bool NeedHerb=Trail.Body.Bleed&&!Trail.Hero&&Medic.Load!=6&&H.Herbalist.IsValid()&&
        MiraRoad::Gap(HerbPoint,MiraRoad::Infirmary)>365.;
    const bool HerbPickup=NeedHerb&&(!NeedMedic||Trail.Carrier>=0);
    const auto Pickup=HerbPickup?Botanist:Rescue;
    int ResponderId=-1;
    if(Family.Clinic&&(NeedMedic||NeedHerb)){
        if(Medic.Carrier>=0&&!H.Watchmen[Medic.Carrier].IsValid())Medic.Carrier=-1;
        if(Trail.Carrier>=0&&!H.Watchmen[Trail.Carrier].IsValid())Trail.Carrier=-1;
        ResponderId=HerbPickup?Trail.Carrier:Medic.Carrier;
        if(ResponderId<0){
            double Nearest=1.e9;
            for(int I=0;I<2;++I)if(Unit.Ready(I)&&H.Watchmen[I].IsValid()){
                const double Range=FVector::Dist2D(H.Watchmen[I]->GetActorLocation(),Pickup);
                if(Range<Nearest){Nearest=Range;ResponderId=I;}
            }
        }
    }
    if(H.Responder!=ResponderId||H.RescueHerb!=HerbPickup){
        H.Responder=ResponderId;H.RescueHerb=HerbPickup;H.RescuePlan=0;
    }
    auto& Garden=Family.Pharmacy.Plot;
    const auto Gate=Garden.Gate();
    const auto Beds=Place(Gate.X,Gate.Y);
    const bool Gathering=Trail.Phase&&Trail.Cover;
    const bool Mission=Medic.Active()&&Medic.Cover&&(Medic.Load>=0||Family.Dispatch(K,Mira.After[K].Step)>=0);
    int Worker=-1;
    if(Garden.NeedsWork(Unit)){
        for(int I=0;I<2;++I)if(I!=ResponderId&&Unit.Ready(I)&&H.Watchmen[I].IsValid()){
            if((Mission&&Medic.Assigned(I))||(Gathering&&Trail.Assigned(I)))continue;
            if(Worker<0)Worker=I;
            if(Garden.Assigned(I)){Worker=I;break;}
        }
    }
    TArray<int> Nearby;
    for(int Id=0;Id<FMath::Min(WildActors.Num(),int(DzEco::Population));++Id){
        auto* Beast=WildActors[Id].Get();
        if(Beast&&Beast->Brain.Health>0&&(Wildlife->animals[Id].live()||WildGroup.find(Id)>=0)&&
           (FVector::Dist2D(PostCentre,Beast->GetActorLocation())<1450.||
            ((Garden.Siege||Worker>=0)&&FVector::Dist2D(Beds,Beast->GetActorLocation())<1050.)||
            (Gathering&&FVector::Dist2D(Botanist,Beast->GetActorLocation())<750.)||
            ((Mission||ResponderId>=0)&&FVector::Dist2D(Rescue,Beast->GetActorLocation())<650.)||
            (ResponderId>=0&&FVector::Dist2D(H.Watchmen[ResponderId]->GetActorLocation(),Beast->GetActorLocation())<250.)))
            Nearby.Add(Id);
    }
    for(int I=0;I<3;++I){
        auto* Guard=H.Watchmen[I].Get();
        if(!Guard||!Unit.Ready(I))continue;
        const bool Bow=I==2;
        const bool GardenDuty=(Garden.Siege&&Garden.Assigned(I))||I==Worker;
        const bool HerbDuty=Gathering&&Trail.Assigned(I)&&!(Mission&&Medic.Assigned(I));
        const bool Escort=GardenDuty||HerbDuty||(Mission&&Medic.Assigned(I));
        const auto Protect=GardenDuty?Beds:HerbDuty?Botanist:Rescue;
        const auto FollowPoint=GardenDuty?Gate:HerbDuty?HerbPoint:Point;
        H.Recovery[I]=FMath::Max(0,H.Recovery[I]-Delta);
        const FVector Feet=Guard->GetActorLocation();
        const FVector Hand=Feet+FVector(0,0,Bow?146:100);
        // Ground attackers can breach the tower at its foot. Put the casualty by the ladder.
        const FVector AidPoint=Bow?Place(HomeX-Side*395,-155):Feet;
        const FVector ThreatPoint=Bow?Place(HomeX-Side*395,-320):Feet;
        auto& D=Unit.Crew[I];
        if(!D.Rest)for(int Id:Nearby){
            auto* Attacker=WildActors[Id].Get();
            if(!Attacker||Attacker->Brain.Health<=0)continue;
            const auto Beast=Attacker->GetActorLocation();
            const auto Start=ThreatPoint+FVector(0,0,95);
            if(FVector::Dist(Start,Beast)>(Bow?265.:190.)||!Clear(Start,Beast))continue;
            const auto Offset=AidPoint-Centre;
            const int Harm=(Bow?16:24)+Attacker->Brain.Level/4;
            if(D.Hurt(Harm,FMath::RoundToInt(Offset.X),FMath::RoundToInt(Offset.Y))){
                MiraSay(FString::Printf(TEXT("%s   •   Strażnik krwawi! 60 s na ratunek. Strona 27."),UTF8_TO_TCHAR(DzHabitat::Names[K])));
            }
            break;
        }
        if(!D.Health){
            if(Medic.Carrier==I)Medic.Carrier=-1;
            if(Trail.Carrier==I)Trail.Carrier=-1;
            continue;
        }
        if(I==ResponderId){
            H.RescueWorker(Family,Mira.After[K].Step,I,Delta);
            continue;
        }
        int Target=-1;
        double Best=GardenDuty?4100.:Bow?1950.:1100.;
        for(int Id:Nearby){
            auto* Beast=WildActors[Id].Get();
            if(!Beast)continue;
            const auto Aim=Beast->GetActorLocation();
            if(Escort?FVector::Dist2D(Aim,Protect)>(GardenDuty?900.:HerbDuty?610.:480.):
               FVector::Dist2D(Aim,PostCentre)>1450.)continue;
            const double Gap=FVector::Dist(Hand,Aim);
            if(Gap>Best||!Clear(Hand,Aim))continue;
            Target=Id;Best=Gap;
            if(Beast==H.Raider.Get())break;
        }
        FVector Dest=Feet;
        if(Target>=0)Dest=WildActors[Target]->GetActorLocation();
        else if(I==Worker){
            Dest=Place(Gate.X-65,Gate.Y-40);
            if(FVector::Dist2D(Feet,Dest)<85.&&Garden.Mend(Delta,Unit))
                MiraSay(TEXT("Strażnik naprawił zabezpieczenia ogrodu."));
        }
        else if(Escort)Dest=Place(FollowPoint.X+(I?88:-88),FollowPoint.Y-48);
        else if(!Family.Inhabited())Dest=Place(685+140*I,-65);
        else if(!Bow){
            static constexpr double Path[][2]={{260,-115},{845,-115},{845,28},{260,28}};
            int& N=H.Route[I];
            Dest=Place(HomeX-Side*Path[N][0],Path[N][1]);
            if(FVector::Dist2D(Feet,Dest)<24.)N=(N+1)%4;
        }
        const FVector Forward=(Dest-Feet).GetSafeNormal2D();
        FVector Next=Feet;
        if(!Bow&&(Target<0||Best>145.)){
            const double Speed=Escort?425.:Target<0?108.:240.+Unit.Drill*25.;
            const double Stride=FMath::Min(Speed*Dt,FVector::Dist2D(Feet,Dest));
            const double Limit=Escort||!Family.Inhabited()?4180.:FMath::Max(1350.,FVector::Dist2D(Feet,Centre)+1.);
            const FVector Up(0,0,92);
            const FCollisionQueryParams Query(SCENE_QUERY_STAT(MiraPatrol),false);
            for(int Turn:{0,55,-55,90,-90}){
                const FVector Local=Feet+Forward.RotateAngleAxis(Turn,FVector::UpVector)*Stride-Origin;
                const FVector Trial=Origin+FVector(Local.X,Local.Y,DzValley::SurfaceZ(Local.X,Local.Y));
                if(FVector::Dist2D(Trial,Centre)>Limit||FMath::Abs(Trial.Z-Feet.Z)>28.)continue;
                const auto* Partner=H.Watchmen[1-I].Get();
                if(Partner&&FVector::Dist2D(Trial,Partner->GetActorLocation())<62.&&
                   FVector::Dist2D(Trial,Partner->GetActorLocation())<=FVector::Dist2D(Feet,Partner->GetActorLocation()))continue;
                if(GetWorld()->SweepTestByChannel(Feet+Up,Trial+Up,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(24.f,72.f),Query))continue;
                Next=Trial;break;
            }
        }
        if(Target>=0&&!H.Recovery[I]){
            if(Bow&&H.Shaft.IsValid()&&H.FlightEnd<=0){
                H.ShotStart=Hand;
                H.Flight=0;H.FlightEnd=Best/2400.;
                H.ShotVelocity=(Dest-Hand)/H.FlightEnd+FVector(0,0,490*H.FlightEnd);
                H.ShotTarget=WildActors[Target];
                H.Shaft->SetWorldLocationAndRotation(Hand,H.ShotVelocity.Rotation());
                H.Shaft->SetVisibility(true);
                H.Recovery[I]=Unit.Delay(true);
            }else if(!Bow&&Best<=165.){
                Strike(Target,Hand,I);
                H.Recovery[I]=Unit.Delay(false);
            }
        }
        const double Swing=I==Worker&&Target<0&&FVector::Dist2D(Feet,Dest)<85.?double(Garden.WorkMs%800)/800.:FMath::Clamp((H.Recovery[I]-Unit.Delay(Bow)+400)/400.,0.,1.);
        const auto Facing=Forward.IsNearlyZero()?Guard->GetActorRotation().Yaw:Forward.Rotation().Yaw;
        Guard->StandWatch(Next,Facing,float(Dt),Swing);
    }
}
