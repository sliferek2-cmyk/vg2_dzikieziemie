// The quest guide, E interaction and journal consult the same distances and inventory.
bool ASurvivalCharacter::MiraNear(int G) const {
    FVector D=GetActorLocation()-MiraPoint(Mira.World,G);
    if(MiraLand::Cave(G)){
        auto Axis=MiraLand::Forward(G);
        return D.Size2D()<=210. && D.Dot(Axis)<=165 && D.Z>-70 && D.Z<265;
    }
    return D.Size2D()<(G>=10?235.:G==0?280.:460.) && FMath::Abs(D.Z-90)<230.;
}
void ASurvivalCharacter::MiraSay(const FString& Text){
    NoteM=Text;NoteTimeM=7;
    if(Inventory)Inventory->SetNotice(Text);
}
int ASurvivalCharacter::MiraRaw(int K) const {
    const auto Item=MiraBook::Raw[K];
    int Loose=Item==ESurvivalItem::None?0:Inventory->CountItem(Item);
    // Include previous campaign supplies and hunted rations. Loose inventory is used last.
    return Loose+Mira.Stock[K];
}
bool ASurvivalCharacter::MiraGather(int K){
    if(K<0||K>=8||!MiraNear(10+K))return false;
    int N=Mira.World*8+K;
    if(Mira.Harvested[N]>=8){
        MiraSay(FString::Printf(TEXT("Złoże wyczerpane. Odnowa za %d s."),Mira.Regrow[N]));return false;
    }
    auto Type=MiraBook::Raw[K];
    if(Type==ESurvivalItem::None){
        if(Mira.Stock[K]>=99){MiraSay(TEXT("Brak wolnego miejsca w sakwie."));return false;}
        ++Mira.Stock[K];
    }else if(Inventory->AddItem(Type,1)!=1){
        MiraSay(TEXT("Za ciężko. Zwolnij miejsce w plecaku lub przerób zapasy."));return false;
    }
    ++Mira.Harvested[N];Mira.Regrow[N]=90;
    MiraUpdatePile(N);
    MiraSay(FString::Printf(TEXT("+1 %s    Masz %d    Pozostało %d/8"),MiraBook::MiraTags[K+10],MiraRaw(K),8-Mira.Harvested[N]));
    return true;
}
bool ASurvivalCharacter::MiraCraft(int K,int Count){
    if(!MiraNear(18)||K<0||K>=8||Count<1)return false;
    if(Mira.Made[K]+Count>99){MiraSay(TEXT("Pełna sakwa wyrobów."));return false;}
    if(MiraRaw(K)<Count){MiraSay(TEXT("Brakuje surowca."));return false;}
    int FromBag=FMath::Min(Count,Mira.Stock[K]);
    if(FromBag<Count && !Inventory->Model.RemoveType(static_cast<SurvivalInventory::Item>(MiraBook::Raw[K]),Count-FromBag))return false;
    Mira.Stock[K]-=FromBag;
    Mira.Made[K]+=Count;
    MiraSay(FString::Printf(TEXT("Wykonano   %s × %d    W sakwie %d"),MiraBook::Product[K],Count,Mira.Made[K]));
    return true;
}
bool ASurvivalCharacter::MiraPrepare(int K,int Qty,int Target,bool Accept){
    using namespace MiraBook;
    // Optional regional substitution for all deliveries and portal materials.
    int Left=Qty-Mira.Made[K], Have=MiraRaw(K);
    if(Left>0){
        const int Recommended=BestRegion(Inventory->HeroStats().Level());
        for(int I=0;I<10;I++){
            int Region=DzHabitat::Order[(10+Recommended-I)%10];
            int Class=K==0||K==1||K==7?3:K==3||K==4?0:1;
            if(LocalGoods.stock[Region][Class]<1)continue;
            HintM+=FString::Printf(TEXT("   T   Zamiennik   %s"),*GoodsName(Region,Class));
            if(PickM%2){
                GoalM=18;
                ChoiceM=FString::Printf(TEXT("1 × %s   >   %s × %d"),*GoodsName(Region,Class),Product[K],Left);
                ActionM=TEXT("Zużyj zamiennik");
                if(Accept&&MiraNear(18)){
                    --LocalGoods.stock[Region][Class];Mira.Made[K]+=Left;PickM=0;
                    MiraSay(TEXT("Wyrób gotowy. Dostarcz go do celu."));
                }
                return false;
            }
            break;
        }
    }
    RecipeM=K;
    int N=8*Mira.World+K;
    SupplyM=FString::Printf(TEXT("%s   %d     /     %s   %d z %d"),MiraTags[K+10],Have,Product[K],Mira.Made[K],Qty);
    if(Left>0){
        if(Have<Left){
            GoalM=K+10;
            ActionM=Mira.Harvested[N]<8?FString::Printf(TEXT("Zbierz   %s   +1"),MiraTags[GoalM]):
                FString::Printf(TEXT("Odnowa za %d s"),Mira.Regrow[N]);
            ChoiceM=TEXT("Zbieraj przy proporcu lub użyj zapasów z plecaka.");
            if(Accept&&MiraNear(GoalM))MiraGather(K);
        }else{
            GoalM=18; BatchM=Left;
            ActionM=FString::Printf(TEXT("Wykonaj   %s × %d"),Product[K],Left);
            ChoiceM=TEXT("Warsztat stoi obok łuku. Wykonanie zużywa surowce.");
            if(Accept&&MiraNear(18))MiraCraft(K,Left);
        }
        return false;
    }
    GoalM=Target;
    BatchM=-1;
    ChoiceM=FString::Printf(TEXT("Gotowe do oddania   %s × %d"),Product[K],Qty);
    if(!Accept||!MiraNear(Target))return false;
    Mira.Made[K]-=Qty;
    return true;
}
bool ASurvivalCharacter::MiraInteract(){
    if(bClimbing||bBuildMode||MenuVisible||bStartingStyle||bJournalOpen||Atlas||RidingDemo||!Valley.IsValid())return false;
    if(MiraLand::Cave(GoalM)&&MiraNear(GoalM)&&!ActionM.IsEmpty()&&PageM<=1){
        MiraAction(true);MiraAction(false);
        if(NoteTimeM>0)Inventory->SetNotice(NoteM);
        return true;
    }
    if(PageM<7&&RecipeM>=0&&BatchM==-1&&MiraNear(GoalM)){
        MiraAction(true);MiraAction(false);
        if(NoteTimeM>0)Inventory->SetNotice(NoteM);
        return true;
    }
    if(MiraNear(18)){
        if(RecipeM>=0&&BatchM>0){MiraCraft(RecipeM,BatchM);MiraAction(false);}
        else{PageM=17;PickM=FMath::Max(0,RecipeM);MiraOpen=true;MiraAction(false);}
        return true;
    }
    for(int K=0;K<8;K++)if(MiraNear(10+K)){
        MiraGather(K);MiraAction(false);return true;
    }
    for(int I=0;I<5;I++)if(MiraNear(I+5)&&!Mira.Accepted[5*Mira.World+I]&&!Mira.Local[5*Mira.World+I]){
        PageM=I+2;PickM=0;MiraAction(true);MiraAction(false);MiraOpen=true;return true;
    }
    return false;
}
