#pragma once
#include "SurvivalTreeChoice.h"

/** Layout in virtual 1600 by 900 coordinates. All text is live and draws from the same model as End. */
namespace DzTree {
struct Lore {const TCHAR* Name; const TCHAR* NodesText[5]; const TCHAR* First; const TCHAR* Second;};
static const Lore Book[]={
    {TEXT("Drwalstwo"),{TEXT("Ślad siekiery"),TEXT("Kora i popiół"),TEXT("Ogień pod korą"),TEXT("Żywica"),TEXT("Czarny dąb")},TEXT("Gdy ogień przygasa, nawet kora"),TEXT("może dać siłę do marszu.")},
    {TEXT("Górnictwo"),{TEXT("Pęknięcie skały"),TEXT("Chłód żyły"),TEXT("Serce lodowca"),TEXT("Głos głębin"),TEXT("Kamienna krew")},TEXT("Pod warstwą czarnej skały"),TEXT("kryje się wilgoć dawnych zim.")},
    {TEXT("Rzemiosło"),{TEXT("Pierwsze żelazo"),TEXT("Oszczędny ruch"),TEXT("Rytm kowadła"),TEXT("Hartowanie"),TEXT("Mistrz kuźni")},TEXT("Młot uczy, kiedy oszczędzić siły."),TEXT("Ta lekcja przydaje się w ucieczce.")},
    {TEXT("Walka"),{TEXT("Straż przy ogniu"),TEXT("Oddech ocalałego"),TEXT("Pośród poległych"),TEXT("Krwawy trop"),TEXT("Ostatnia warta")},TEXT("Kiedy cichną ostrza, pierwszy"),TEXT("oddech należy do żywych.")},
    {TEXT("Siła"),{TEXT("Ciężar ostrza"),TEXT("Żelazny chwyt"),TEXT("Ostatni cios"),TEXT("Gniew"),TEXT("Łamacz kości")},TEXT("Krew na rękojeści przypomina,"),TEXT("że kolejny cios może być ostatni.")},
    {TEXT("Zręczność"),{TEXT("Cięciwa"),TEXT("Lot kruka"),TEXT("Cisza przed świtem"),TEXT("Oko nocy"),TEXT("Biały kruk")},TEXT("Gdy las milknie, nie wypuszczaj"),TEXT("strzały na ostatnim oddechu.")},
    {TEXT("Wytrzymałość"),{TEXT("Upór serca"),TEXT("Głęboki oddech"),TEXT("Głód nie ma twarzy"),TEXT("Stalowe płuca"),TEXT("Nieugięty")},TEXT("Pusty bukłak nie zwalnia cię"),TEXT("z nocnej warty.")},
    {TEXT("Inteligencja"),{TEXT("Stary zapis"),TEXT("Próba ognia"),TEXT("Wiedza z popiołów"),TEXT("Znaki krwi"),TEXT("Pamięć ruin")},TEXT("Z lektury cudzych błędów"),TEXT("rodzi się twoja przewaga.")},
    {TEXT("Survival"),{TEXT("Suchy prowiant"),TEXT("Łyk rosy"),TEXT("Długi post"),TEXT("Zimowy sen"),TEXT("Ostatnia racja")},TEXT("Kiedy puszcza milczy, oszczędzaj"),TEXT("każdy łyk i każdy kęs.")},
    {TEXT("Zbieractwo"),{TEXT("Ślady w mchu"),TEXT("Czarna kora"),TEXT("Pył rud"),TEXT("Słuch ziemi"),TEXT("Dary pustkowia")},TEXT("Martwy pień i pęknięta skała"),TEXT("zdradzają, gdzie szukać dalej.")},
    {TEXT("Mobilność"),{TEXT("Lekki krok"),TEXT("Wilczy trucht"),TEXT("Między cierniami"),TEXT("Pogoń cienia"),TEXT("Wiatr północy")},TEXT("Słyszysz za sobą drugi oddech."),TEXT("Do ognia jeszcze daleko.")},
    {TEXT("Regeneracja"),{TEXT("Puls"),TEXT("Powrót tchu"),TEXT("Spokój krwi"),TEXT("Drugi oddech"),TEXT("Serce wilka")},TEXT("Pomiędzy uderzeniami serca"),TEXT("jest czas na jeszcze jeden ruch.")}
};
/** The selection and its progression requirements calculated once per frame. */
struct Page {
    const DzHero::Progress& P;
    const SurvivalStory::Model& Story;
    int I;
    int Traits;
    int Preview;
    Point Mouse{-1,-1};
    int Hover=Outside;
    /** Resolve the default selection to the next tier or the final owned tier. */
    int Focus() const {return Preview<0?Next(P,I,Traits):Preview;}
    /** Get the chapter offset in the illustrated book. */
    int Entry(int Row) const {return Row+Traits*4;}
    /** Return the displayed number of unspent points. */
    int Points() const {return Traits==2?P.Budget(I):(!Traits && I<3?P.Rank(I)-P.Talents[I]:P.Free());}
    /** Use the real gate, not the mere availability of a point. */
    bool Ready() const {return Available(P,I,Traits,Story) && Focus()==Next(P,I,Traits);}
    /** Describe the next step for the selected symbol. */
    FString Hint() const {
        if(!DzHero::Discovered(Traits?int(DzHero::Wood):I,Story))
            return !Traits && I==DzHero::Craft?TEXT("Zbierz 6 drewna i 6 kory dla mentora."):TEXT("Porozmawiaj z mentorem.");
        if(Focus()<Owned(P,I,Traits,Story)) return TEXT("Ten węzeł już znasz.");
        if(Focus()>Next(P,I,Traits))return TEXT("Najpierw poznaj poprzedni węzeł.");
        if(Ready())return TEXT("LPM    •    Wydaj 1 punkt na stałe");
        if(Entry(I)==8 || Entry(I)==11)return TEXT("+2 pasywne co 10 poziomów.");
        if(Entry(I)<3 || Entry(I)==9)return TEXT("Zdobądź więcej praktyki.");
        return TEXT("Kolejny punkt po awansie.");
    }
    /** Show the selected tier's cumulative bonus with no stacking of previous tiers. */
    FString Effect() const {
        const int Branch=Entry(I);
        const int Tier=std::max(Focus()+1,P.Learned(Branch));
        const int Extra=P.Growth(Branch);
        if(Traits==2){
            if(I==0)return FString::Printf(TEXT("Głód i pragnienie −%d%%"),3*Tier+Extra);
            if(I==1)return FString::Printf(TEXT("+%d praktyki za kłodę lub złoże"),Tier+Extra);
            if(I==2)return FString::Printf(TEXT("Chód i sprint +%d%%"),3*Tier+Extra);
            return FString::Printf(TEXT("Regeneracja energii +%d%%"),4*Tier+Extra);
        }
        if(Traits){
            if(I==0)return FString::Printf(TEXT("+%d%% obrażeń w zwarciu"),4*Tier+Extra);
            if(I==1)return FString::Printf(TEXT("+%d%% obrażeń pocisków"),4*Tier+Extra);
            if(I==2)return FString::Printf(TEXT("Koszt sprintu mniejszy o %d%%"),4*Tier+Extra);
            return FString::Printf(TEXT("+%d praktyki za wytworzony przedmiot"),Tier+Extra);
        }
        const int Value=P.Rank(I)+5*Tier+Extra;
        if(I==0)return FString::Printf(TEXT("Głód narasta o %d%% wolniej"),Value);
        if(I==1)return FString::Printf(TEXT("Utrata wody mniejsza o %d%%"),Value);
        if(I==2)return FString::Printf(TEXT("Koszt sprintu mniejszy o %d%%"),Value);
        return FString::Printf(TEXT("Regeneracja energii +%d%%"),Value);
    }
    /** Mastery can have a conditional effect beyond its permanent bonus. */
    FString Detail() const {
        if(Traits==2){
            if(I==1)return TEXT("Odbieraj drewno i urobek.");
            if(I==2)return TEXT("100 m marszu lub biegu daje 1 PD.");
            return TEXT("2 punkty pasywne co 10 poziomów.");
        }
        if(Traits){
            if(std::max(Focus()+1,P.Learned(Entry(I)))<3)return TEXT("Premia rośnie wraz ze stopniem.");
            const TCHAR* Master[]={TEXT("Do 35 pkt zdrowia dodatkowo +8%."),TEXT("Od 70 pkt energii dodatkowo +8%."),TEXT("Głód i susza zabierają 1,5 PŻ/s."),TEXT("Złoże daje +2 praktyki.")};
            return Master[I];
        }
        const TCHAR* Action[]={TEXT("kłodę"),TEXT("urobek"),TEXT("wykonanie przedmiotu"),TEXT("pokonanego wroga")};
        return I==3?FString(TEXT("+10 PD za pokonanego wroga")):FString::Printf(TEXT("+%d praktyki za %s"),P.RewardFor(I,1),Action[I]);
    }
};
static const FLinearColor Gold(.94f,.62f,.255f),Bone(.95f,.89f,.73f),Dim(.52f,.61f,.59f),
    Patina(.35f,.86f,.69f),Shadow(.017f,.027f,.032f),Wire(.24f,.30f,.29f),Rust(.82f,.40f,.17f);

/** Draw the chapter heading, XP and the two independent point budgets. */
template<class Brush> void Top(Brush& B,const Page& V){
    B.Icon(20,84,66,79,Gold);
    B.Text(V.Traits==2?TEXT("Szlaki Dziczy"):V.Traits?TEXT("Blizny Ocalałego"):TEXT("Księga Ocalałego"),137,34,40,Bone,1,0,490);
    B.Text(V.Traits==2?TEXT("SURVIVAL    /    III"):V.Traits?TEXT("CECHY    /    II"):TEXT("UMIEJĘTNOŚCI    /    I"),140,86,15,Gold);
    B.Text(FString::Printf(TEXT("Poziom %d"),V.P.Level()),730,V.P.Level()==50?48:30,27,Bone,1);
    if(V.P.Level()<50){
        const int End=V.P.Level()*10;
        B.Text(FString::Printf(TEXT("%d / %d PD"),V.P.Total(),End),1020,40,17,Dim,0,2);
        B.Bar(730,82,290,5,Wire);
        B.Bar(730,82,290.f*V.P.Total()/End,5,Gold);
    }
    B.Text(V.Entry(V.I)<3 || V.Entry(V.I)==9?TEXT("PRAKTYKA"):V.Entry(V.I)==8 || V.Entry(V.I)==11?TEXT("PASYWNE"):TEXT("PUNKTY POSTACI"),1451,40,17,Gold,0,2);
    B.Text(TEXT("do wydania"),1451,67,18,Dim,0,2);
    B.Icon(27,1510,65,78,Bone);
    B.Text(FString::Printf(TEXT("%d"),V.Points()),1510,45,32,Bone,1,1);
}

/** Route links behind each medallion. Owned segments stay gold regardless of focus. */
template<class Brush> void Links(Brush& B,const Page& V,int I){
    Point A={550,727};
    const int Has=Owned(V.P,I,V.Traits,V.Story);
    for(int J=0;J<5;J++){
        const Point D=Nodes[I][J];
        const float Mid=(A.Y+D.Y)*.5f;
        const FLinearColor Tint=J<Has?Gold:(J==Has && Available(V.P,I,V.Traits,V.Story)?Patina:Wire);
        for(int Layer=0;Layer<2;Layer++){
            const float W=Layer?2.5f:7.f;
            const auto C=Layer?Tint:Shadow;
            B.Line(A.X,A.Y,A.X+(D.X-A.X)*.25f,Mid+17,C,W);
            B.Line(A.X+(D.X-A.X)*.25f,Mid+17,D.X-(D.X-A.X)*.25f,Mid-17,C,W);
            B.Line(D.X-(D.X-A.X)*.25f,Mid-17,D.X,D.Y,C,W);
        }
        B.Icon(23,(D.X+A.X)*.5f,Mid,27,Tint);
        A=D;
    }
}

/** Map five tiers to engraved symbols in the existing atlas. */
inline int Glyph(int Entry,int J){
    constexpr int Wild[4][5]={{2,4,0,5,20},{1,0,3,4,21},{15,16,17,9,10},{18,19,20,11,14}};
    return Entry>=8?Wild[Entry-8][J]:Entry*3+J%3;
}
/** Highlight the inspected node independently of purchase state. */
template<class Brush> void Branch(Brush& B,const Page& V,int I){
    const int Has=Owned(V.P,I,V.Traits,V.Story);
    const bool Chosen=V.I==I;
    const int Entry=V.Entry(I);
    const Point Tip=Nodes[I][4];
    B.Text(Book[Entry].Name,Tip.X,Tip.Y-116,25,Chosen?Gold:Bone,1,1,230);
    const auto Caption=FString::Printf(TEXT("Poznane   %d / 5"),Has);
    B.Text(Caption,Tip.X,Tip.Y-82,16,Chosen?Gold:Dim,0,1);
    for(int J=0;J<5;J++){
        const Point D=Nodes[I][J];
        const bool Focus=Chosen && V.Focus()==J;
        const int State=J<Has?1:(J==Has && Available(V.P,I,V.Traits,V.Story)?2:0);
        const auto Tint=State==1?Gold:(State==2?Patina:(Focus?Bone:Dim));
        const float Size=Focus?90.f:76.f;
        const bool Over=V.Hover==5*I+J;
        if(Over){
            const auto Accent=State==2?Patina:Gold;
            B.Icon(28,D.X,D.Y,229,Accent);
            B.Icon(29,D.X,D.Y,108,Accent);
            for(int Side:{-1,1}){
                const float X=D.X+Side*75;
                B.Line(X+Side*9,D.Y-7,X,D.Y,Accent,3);
                B.Line(X+Side*9,D.Y+7,X,D.Y,Accent,3);
            }
        }
        if(Focus){
            B.Icon(28,D.X,D.Y,190,FLinearColor(.9f,.46f,.11f,.66f));
            B.Icon(29,D.X,D.Y,108,Over?Bone:Gold);
        }
        B.Icon(24+State,D.X,D.Y,Size,FLinearColor::White);
        B.Icon(Glyph(Entry,J),D.X,D.Y,Size*1.17f,Over?Bone:Tint);
        // Each socket has its own five marks. Unlearned nodes start empty.
        const int Level=V.P.Mastery(Entry,J);
        B.Bar(D.X-34,D.Y+31,68,12,Shadow);
        for(int K=0;K<5;++K)
            B.Bar(D.X-31+13*K,D.Y+35,10,4,K<Level?Gold:Wire);
    }
}

/** Contextual panel with the next purchase guard, progress and current total. */
template<class Brush> void Detail(Brush& B,const Page& V){
    const int I=V.I,J=V.Focus(),Entry=V.Entry(I);
    const int Has=Owned(V.P,I,V.Traits,V.Story);
    const auto& Data=Book[Entry];
    const auto Tint=J<Has?Gold:(V.Ready()?Patina:Dim);
    B.Text(Data.Name,1315,172,21,Gold,1,1);
    B.Icon(28,1315,268,203,FLinearColor(.82f,.49f,.12f,.38f));
    B.Icon(27,1315,268,129,FLinearColor::White);
    B.Icon(Glyph(Entry,J),1315,268,155,Bone);
    B.Text(Data.NodesText[J],1315,342,32,Bone,1,1,407);
    B.Text(J<Has?TEXT("POZNANE"):(V.Ready()?TEXT("DOSTĘPNE"):TEXT("ZABLOKOWANE")),1315,388,15,Tint,0,1);
    const int Level=V.P.Mastery(Entry,J);
    const int Local=Level?Level:1;
    const bool Units=Entry==7 || Entry==9;
    const int Base=Entry<4?5:Units?1:(Entry==8 || Entry==10?3:4);
    B.Text(Level?FString::Printf(TEXT("POZIOM   %d / 5"),Local):FString(TEXT("PO ODBLOKOWANIU   1 / 5")),
        1315,422,17,Gold,0,1,396);
    for(int K=0;K<5;++K){
        const float X=1118+K*80;
        B.Bar(X,456,74,31,K<Level?FLinearColor(.07f,.18f,.15f):Shadow);
        B.Bar(X,486,74,2,K<Level?Gold:Wire);
        const int Amount=Base+K;
        const auto Label=Units?FString::Printf(TEXT("+%d"),Amount):FString::Printf(TEXT("%d%%"),Amount);
        B.Text(Label,X+37,460,17,K<Level?Gold:Dim,0,1,70);
    }
    B.Text(TEXT("PREMIA GAŁĘZI"),1115,511,15,Gold);
    if(J>=Has) B.Text(TEXT("PO ROZWINIĘCIU"),1514,511,15,Dim,0,2);
    B.Text(V.Effect(),1115,536,21,Bone,0,0,398);
    B.Text(V.Detail(),1115,569,18,Dim,0,0,396);
    if(Level){
        const TCHAR* Source[]={TEXT("Ścinaj drzewa"),TEXT("Wydobywaj surowce"),TEXT("Wytwarzaj przedmioty"),
            TEXT("Pokonuj wrogów"),TEXT("Pokonuj wrogów"),TEXT("Pokonuj wrogów"),TEXT("Podróżuj pieszo"),
            TEXT("Wytwarzaj przedmioty"),TEXT("Podróżuj pieszo"),TEXT("Zbieraj drewno i urobek"),
            TEXT("Podróżuj pieszo"),TEXT("Podróżuj pieszo")};
        const int Value=V.P.Study[Entry][J],Goal=DzHero::StudySteps[Level<5?Level:4];
        B.Text(Level==5?TEXT("Maksymalny poziom"):Source[Entry],1115,618,17,Bone,0,0,255);
        B.Text(FString::Printf(TEXT("%d / %d"),Value,Goal),1514,618,17,Gold,0,2);
        B.Bar(1115,651,398,5,Wire);
        if(Value)B.Bar(1115,651,398.f*Value/Goal,5,Patina);
        if(Level<5)B.Text(Units?TEXT("Awans   +1 praktyki"):TEXT("Awans   +1 pkt proc. do premii"),1115,665,16,Dim);
    }else if(Entry<3 || Entry==9){
        const int Value=Entry==9?V.P.Gather():V.P.Practice[I];
        const int Goal=DzHero::Threshold[J+1];
        B.Text(FString::Printf(TEXT("Praktyka   %d / %d"),Value,Goal),1115,638,18,Bone);
        B.Bar(1115,674,398,4,Wire);
        if(Value)B.Bar(1115,674,398.f*(Value>Goal?Goal:Value)/Goal,4,Gold);
    }else{
        B.Text(FString::Printf(TEXT("Postać   %d"),V.P.Free()),1115,641,19,Bone);
        B.Text(FString::Printf(TEXT("Pasywne   %d"),V.P.Passive()),1514,641,19,Gold,0,2);
    }
    B.Bar(1108,705,414,53,V.Ready()?FLinearColor(.035f,.127f,.108f):Shadow);
    if(V.Hover==SpendButton && V.Ready())B.Bar(1108,754,414,4,Patina);
    B.Text(Level?FString(Level==5?TEXT("Mistrzostwo"):TEXT("Rozwijasz przez praktykę")):V.Hint(),1315,718,20,V.Ready()?Patina:Bone,0,1,388);
}

/** Draw a short, stable tooltip between the inner branches, away from the mouse. */
template<class Brush> void Tooltip(Brush& B,const Page& V){
    if(V.Hover<0 || V.Hover>=PageButton)return;
    const bool Learned=V.Focus()<Owned(V.P,V.I,V.Traits,V.Story);
    const auto Color=V.Ready()?Patina:(Learned?Gold:Dim);
    B.Bar(446,331,208,70,Shadow);
    B.Bar(446,331,208,2,Color);
    B.Bar(446,399,208,2,Color);
    B.Text(Book[V.Entry(V.I)].NodesText[V.Focus()],550,341,19,Bone,1,1,192);
    B.Text(V.Ready()?TEXT("LPM   •   1 punkt"):(Learned?TEXT("Poznane"):TEXT("Zablokowane")),550,372,16,Color,0,1);
}
/** Draw the same game cursor during normal play and packaged offscreen tests. */
template<class Brush> void Cursor(Brush& B,const Page& V){
    const float X=V.Mouse.X,Y=V.Mouse.Y;
    if(X<0 || Y<0 || X>=1600 || Y>=900)return;
    for(int Pass=0;Pass<2;++Pass){
        const auto Color=Pass?Bone:Shadow;
        const float W=Pass?2.5f:6.f;
        B.Line(X,Y,X+4,Y+24,Color,W);
        B.Line(X+4,Y+24,X+10,Y+16,Color,W);
        B.Line(X+10,Y+16,X+21,Y+15,Color,W);
        B.Line(X+21,Y+15,X,Y,Color,W);
        B.Line(X+10,Y+16,X+17,Y+27,Color,W);
    }
    B.Line(X+4,Y+6,X+7,Y+15,Gold,3);
}
/** Give page navigation and dismissal distinct mouse targets. */
template<class Brush> void Footer(Brush& B,const Page& V){
    B.Text(TEXT("[  ]  Gałąź    PgUp  Węzeł    LPM / End  Rozwiń"),52,845,19,Bone,0,0,542);
    B.Bar(613,833,219,52,V.Hover==PageButton?Wire:Shadow);
    B.Bar(851,833,213,52,V.Hover==CloseButton?Wire:Shadow);
    B.Text(V.Traits==1?TEXT("PgDn   Survival"):V.Traits?TEXT("PgDn   Talenty"):TEXT("PgDn   Cechy"),723,845,19,Gold,0,1);
    B.Text(TEXT("PPM   Zamknij"),957,845,19,Bone,0,1);
    B.Text(TEXT("Świat nie zatrzymuje się."),1546,842,20,Dim,1,2);
}

/** Render the complete chart, using a single texture and no network-side state. */
template<class Brush> void Render(Brush& B,const Page& V){
    B.Backdrop();
    Top(B,V);
    for(int I=0;I<4;I++) Links(B,V,I);
    for(int I=0;I<4;I++) Branch(B,V,I);
    B.Icon(28,550,727,166,FLinearColor(.78f,.36f,.08f,.75f));
    B.Icon(27,550,727,109,FLinearColor::White);
    B.Icon(2,550,727,119,Gold);
    Detail(B,V);
    Footer(B,V);
    Tooltip(B,V);
    Cursor(B,V);
}
}
