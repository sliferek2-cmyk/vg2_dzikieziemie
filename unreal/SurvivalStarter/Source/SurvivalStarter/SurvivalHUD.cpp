#include "SurvivalHUD.h"
#include "SurvivalFieldUI.h"
#include "SurvivalForgeModel.h"
#include "SurvivalHarness.h"
#include "SurvivalTreeView.h"
#include "SurvivalBrood.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "SurvivalStationModel.h"
#include "SurvivalBuildActor.h"
#include "SurvivalPanel.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "SurvivalCharacter.h"
#include "SurvivalVitalsComponent.h"
#include "SurvivalInventoryComponent.h"
#include "SurvivalClimateDirector.h"
#include "EngineUtils.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "UObject/UObjectGlobals.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

namespace DzTree {
/** Map the artboard into any aspect ratio without cropping or stretching. */
struct CanvasBrush {
    ASurvivalHUD& HUD;
    UTexture2D* Atlas;
    const uint8* Advances;
    float X,Y,S;
    /** UVs are given in atlas pixels, screen coordinates in design pixels. */
    void Blit(float U,float V,float W,float H,float A,float B,float Width,float Height,FLinearColor Color){
        HUD.DrawTexture(Atlas,X+A*S,Y+B*S,Width*S,Height*S,U/2048.f,V/2048.f,W/2048.f,H/2048.f,Color,BLEND_Translucent);
    }
    /** Fill a whole 16:9 artboard, excluding the icon rows. */
    void Backdrop(){Blit(.5f,.5f,1599,899,0,0,1600,900,FLinearColor::White);}
    /** Center one of the thirty vector stamps at its target socket. */
    void Icon(int ID,float A,float B,float Size,FLinearColor Color){
        Blit(128*(ID%16)+1,901+128*(ID/16),126,126,A-Size*.5f,B-Size*.5f,Size,Size,Color);
    }
    /** Draw a progress bar or separator. */
    void Bar(float A,float B,float W,float H,FLinearColor Color){
        HUD.DrawRect(Color,X+A*S,Y+B*S,W*S,H*S);
    }
    /** Connect two nodes with a stroke of consistent visual weight. */
    void Line(float A,float B,float C,float D,FLinearColor Color,float Weight){
        HUD.DrawLine(X+A*S,Y+B*S,X+C*S,Y+D*S,Color,Weight*S);
    }
    /** The offline font atlas maps ASCII, Polish diacritics and menu punctuation. */
    static int Glyph(TCHAR Letter){
        if(Letter>=32 && Letter<=126) return int(Letter)-32;
        const TCHAR* Extra=TEXT("ąćęłńóśźżĄĆĘŁŃÓŚŹŻ•—–−");
        for(int I=0;Extra[I];++I) if(Extra[I]==Letter) return 95+I;
        return 31;
    }
    /** Measure before drawing bounded labels. Justification is left, center or right. */
    void Text(const FString& Label,float A,float B,float Size,FLinearColor Color,int Face=0,int Align=0,float Limit=0){
        float Width=0;
        for(int I=0;I<Label.Len();++I)Width+=Advances[128*Face+Glyph(Label[I])]*.5f;
        float Scale=Size/34.f;
        if(Limit>0 && Width*Scale>Limit) Scale=Limit/Width;
        float Start=A-Align*.5f*Width*Scale;
        for(int I=0;I<Label.Len();++I){
            const int G=Glyph(Label[I]);
            if(G)Blit(50*(G%32)+.5f,1430+238*Face+56*(G/32)+.5f,49,55,
                Start-2*Scale,B,49*Scale,55*Scale,Color);
            Start+=Advances[128*Face+G]*.5f*Scale;
        }
    }
};
}

/** Render the same two offers for all clients using the replicated town snapshot. */
void ASurvivalHUD::DrawMarket(const ASurvivalCharacter& Hero)
{
    const float S=FMath::Min(Canvas->SizeX/1160.f,Canvas->SizeY/760.f);
    const float X=Canvas->SizeX*.5f-540*S,Y=Canvas->SizeY*.5f-335*S;
    TArray<FString> Rows;
    for(TActorIterator<ASurvivalClimateDirector> It(GetWorld());It;++It){It->TownStatus.ParseIntoArrayLines(Rows);break;}
    DrawRect(FLinearColor(0,0,0,.68f),0,0,Canvas->SizeX,Canvas->SizeY);
    LedgerBox(DzTree::Shadow,X,Y,1080*S,670*S);
    if(!LoadSkillAtlas()){
        DrawText(Hero.TownText(),DzTree::Gold,X+24,Y+10);
        for(int I=0;I<Rows.Num();++I)DrawText(Rows[I],DzTree::Bone,X+24,Y+42+I*22);
        DrawText(TEXT("F2  Zamknij    F3  Akcja    F4  Towar    F7  Wykonaj"),DzTree::Gold,X+24,Y+252);
        return;
    }
    DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,X,Y,S};
    float MX=-1,MY=-1;
    Hero.PointerXY(MX,MY);
    const int Hover=DzFieldUI::Mouse{MX,MY,float(Canvas->SizeX),float(Canvas->SizeY)}.Market();
    B.Icon(20,66,54,76,DzTree::Gold);
    B.Text(TEXT("Targ i osada"),112,24,39,DzTree::Bone,1);
    B.Text(TEXT("WSPÓLNE ZAPASY"),114,72,14,DzTree::Gold);
    B.Text(Rows.Num()?Rows[0]:FString(TEXT("Oczekiwanie na stan magazynu")),1034,39,23,DzTree::Gold,1,2,590);
    B.Bar(38,106,1004,1,DzTree::Wire);
    for(int I=0;I<2;++I){
        const float A=39+511*I;
        const bool Chosen=Hero.TownAction==int(I?DzWorld::Action::Buy:DzWorld::Action::Sell);
        const auto Tone=Hover==I?DzTree::Patina:Chosen?DzTree::Gold:DzTree::Wire;
        B.Bar(A,131,491,155,Tone);
        B.Bar(A+1,132,489,153,Chosen?FLinearColor(.052f,.071f,.058f):DzTree::Shadow);
        if(Hover==I)B.Icon(28,A+72,209,176,DzTree::Patina);
        B.Icon(Hover==I?26:Chosen?27:24,A+72,209,108,DzTree::Bone);
        if(auto* Image=GetItemIcon(int(I?ESurvivalItem::Food:ESurvivalItem::Wood)))
            DrawTexture(Image,X+(A+40)*S,Y+177*S,64*S,64*S,0,0,1,1,FLinearColor::White);
        else B.Icon(I?0:1,A+72,209,103,DzTree::Gold);
        B.Text(I?TEXT("Kup rację żywności"):TEXT("Sprzedaj deskę"),A+141,149,27,DzTree::Bone,1);
        B.Text(I?TEXT("−3 monety    /    +1 racja"):TEXT("−1 deska    /    +2 monety"),A+141,193,20,DzTree::Gold);
        const FString Status=Rows.IsValidIndex(I+1)?Rows[I+1]:FString(TEXT("Oczekiwanie"));
        B.Text(Status,A+141,233,18,Status==TEXT("Dostępne")?DzTree::Patina:DzTree::Rust);
        if(Chosen)B.Icon(23,A+457,244,38,DzTree::Gold);
    }
    B.Text(TEXT("Stan osady"),43,307,27,DzTree::Bone,1);
    B.Bar(43,352,993,1,DzTree::Wire);
    for(int I=3;I<Rows.Num() && I<7;++I)B.Text(Rows[I],45,365+30*(I-3),18,DzTree::Bone,0,0,990);
    B.Bar(40,496,1000,59,FLinearColor(.031f,.092f,.082f));
    B.Text(Hero.TownText(),62,508,24,DzTree::Bone,1,0,700);
    B.Bar(788,496,252,59,Hover==2?FLinearColor(.07f,.24f,.2f):DzTree::Shadow);
    B.Text(TEXT("F7    Wykonaj"),914,512,20,Hover==2?DzTree::Bone:DzTree::Patina,0,1);
    const TCHAR* Help[]={TEXT("Wybierz sprzedaż jednej deski za 2 monety. Potwierdź przyciskiem Wykonaj."),
        TEXT("Wybierz zakup jednej racji za 3 monety. Trafi do wspólnego magazynu."),
        TEXT("Kliknij, aby wykonać wybraną czynność jeden raz."),TEXT("Przejdź do kolejnej czynności osady."),
        TEXT("Zmień towar przy przenoszeniu zapasów lub nasiona przy siewie."),
        TEXT("Wróć do sprzedaży desek."),TEXT("Zamknij panel i wróć do gry.")};
    const FString Tip=Hover>=0?FString(Help[Hover]):Hero.Inventory->NoticeFresh()?Hero.Inventory->GetNotice():
        FString(TEXT("Wybierz ofertę i kliknij Wykonaj. PPM zamyka targ."));
    B.Text(Tip,45,565,17,DzTree::Gold,0,0,990);
    const TCHAR* Buttons[]={TEXT("F3   Następna akcja"),TEXT("F4   Towar / nasiona"),TEXT("Shift + F2   Targ"),TEXT("F2   Zamknij")};
    for(int I=0;I<4;++I){
        B.Bar(40+252*I,610,244,45,Hover==I+3?DzTree::Wire:DzTree::Shadow);
        B.Text(Buttons[I],162+252*I,620,17,Hover==I+3?DzTree::Gold:DzTree::Bone,0,1);
    }
}

/** Render one engraved gauge, including a non-colour low-value warning. */
void ASurvivalHUD::DrawVital(const FString& Label,float Value,float Y,const FLinearColor& Color)
{
    const float Amount=FMath::Clamp(Value,0.f,100.f);
    const int32 ID=Y<50?18:Y<78?0:Y<106?22:14;
    const auto Tone=Amount<20?DzTree::Rust:Color;
    Stamp(27,39,Y+10,29,DzTree::Bone);
    Stamp(ID,39,Y+10,34,Tone);
    LedgerText(Label,DzTree::Bone,62,Y-2,nullptr,.96f);
    LedgerText(FString::Printf(TEXT("%.0f / 100"),Amount),Tone,193,Y-2,nullptr,.88f);
    if(Amount<20)LedgerText(TEXT("!"),DzTree::Rust,171,Y-3);
    DrawRect(DzTree::Wire,62,Y+17,200,3);
    DrawRect(Tone,62,Y+17,Amount*2,3);
}

/** Samples the local player's live component and displays four readable bars. */
namespace {
const TCHAR* RaceSkill(SurvivalAvatar::Ancestry Kind){
    switch(Kind){
        case SurvivalAvatar::Ancestry::Orc:return TEXT("Kamienna skóra");
        case SurvivalAvatar::Ancestry::Elf:return TEXT("Podmuch");
        case SurvivalAvatar::Ancestry::Gnome:return TEXT("Drugi oddech");
        default:return TEXT("Pierwsza pomoc");
    }
}
}

void ASurvivalHUD::DrawHUD()
{

    Super::DrawHUD();
    if(GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("DZGripQA")))return;
    const auto* OwnerPC=GetOwningPlayerController();
    const auto* Hero=OwnerPC?Cast<ASurvivalCharacter>(OwnerPC->GetPawn()):nullptr;
    if(Canvas && Hero && FParse::Param(FCommandLine::Get(),TEXT("DZBiomeTour"))){
        DrawHuntLevels(*Hero,true);return;
    }
    if(Canvas && Hero && Hero->SheetVisible()){DrawHeroSheet(*Hero);return;}
    if(Canvas && Hero && Hero->Inventory && !Hero->MenuVisible && !Hero->Atlas && !Hero->bTownPanel && !Hero->bInventoryOpen &&
        GetWorld()->GetTimeSeconds()<Hero->Inventory->TrainingUntil)
        LedgerText(Hero->Inventory->TrainingMessage,FLinearColor(.94f,.7f,.32f),24.f,Canvas->SizeY*.38f,nullptr,1.15f);
    // Opt-in inset uses the inventory camera, never an illustrative armour icon.
    if(Canvas && Hero && Hero->BattleLive && FParse::Param(FCommandLine::Get(),TEXT("DZKitReview"))){
        if(auto* Image=Hero->GetPreviewTexture()){
            const float W=Canvas->SizeX*.15f,X=Canvas->SizeX-W-32.f;
            LedgerBox(FLinearColor(.025f,.032f,.037f,.92f),X-4,28,W+8,W*1.25f+46);
            DrawTexture(Image,X,32,W,W*1.25f,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            LedgerText(TEXT("GRACZ   /   EKWIPUNEK"),FLinearColor(.93f,.74f,.43f),X+12,39+W*1.25f,nullptr,1.3f);
        }
    }
    // Keep eyes and cheek scars visible in the opt-in automated face review.
    if(FParse::Param(FCommandLine::Get(),TEXT("DZFaceReview")) &&
       FParse::Param(FCommandLine::Get(),TEXT("DZValleyBattle")))return;
    if(!FParse::Param(FCommandLine::Get(),TEXT("ShowTestHUD")) && (FParse::Param(FCommandLine::Get(),TEXT("HouseQA")) || FParse::Param(FCommandLine::Get(),TEXT("TreeQA")))) return;
    bGridVisible=false;StyleH=0;
    if(!Canvas) return;
    const APlayerController* PC = GetOwningPlayerController();
    const ASurvivalCharacter* Character = PC ? Cast<ASurvivalCharacter>(PC->GetPawn()) : nullptr;
    if (!Character || !Character->Vitals) return;
    if(Character->MenuVisible){
        const FDZPanel G(Canvas->SizeX,Canvas->SizeY,true);
        const FLinearColor Gold(.98f,.7f,.32f), Light(.91f,.93f,.86f);
        const auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
            LedgerBox(Color,G.X+X*G.S,G.Y+Y*G.S,W*G.S,H*G.S);
        };
        const auto Text=[&](const TCHAR* Msg,float X,float Y,float Size,FLinearColor Color){
            LedgerText(Msg,Color,G.X+X*G.S,G.Y+Y*G.S,nullptr,Size*G.S);
        };
        LedgerBox(FLinearColor(0,0,0,.62),0,0,Canvas->SizeX,Canvas->SizeY);
        Box(0,0,800,600,FLinearColor(.015,.026,.025,.97));
        Box(0,0,800,4,Gold);
        Text(TEXT("DZIKIE ZIEMIE"),32,23,1.9f,Gold);
        Text(TEXT("PAUZA    /    STEROWANIE"),495,32,1.2f,Light);
        Box(32,77,736,1,FLinearColor(.18,.16,.12));
        const TCHAR* Keys[]={TEXT("WASD"),TEXT("Shift / Ctrl"),TEXT("Spacja"),TEXT("E"),TEXT("Tab / I"),TEXT("F / Enter"),TEXT("1–4 / 5–6"),TEXT("7–8 / 0"),TEXT("J / F2"),TEXT("F5 / F6"),TEXT("B"),TEXT("LPM"),TEXT("PPM"),TEXT("F / ŚPM"),TEXT("Strzałki"),TEXT("Enter / Q"),TEXT("R / X / H"),TEXT("L"),TEXT("F8 / Shift"),TEXT("O / F10")};
        const TCHAR* Info[]={TEXT("Ruch"),TEXT("Sprint / kucanie"),TEXT("Skok"),TEXT("Interakcja, drzwi, winda"),TEXT("Plecak"),TEXT("Użyj przedmiotu"),TEXT("Skróty / topór i kilof"),TEXT("Broń / pięści"),TEXT("Dziennik / osada"),TEXT("Zapis / odczyt w kreatorze"),TEXT("Młotek budowlany"),TEXT("Wybierz projekt lub postaw"),TEXT("Budowa / rozbiórka"),TEXT("Katalog / pobierz wzór"),TEXT("Projekt i kategoria"),TEXT("Wybierz / materiał"),TEXT("Obrót, rozbiórka, naprawa"),TEXT("Materiały w demo"),TEXT("Wsiądź, zsiądź / galop"),TEXT("Pogoda / Shift+F10 bok")};
        Text(TEXT("BOHATER"),32,95,1.15f,Gold);Text(TEXT("BUDOWA I DEMO"),412,95,1.15f,Gold);
        for(int32 I=0;I<20;++I){
            const auto X=I<10?32.f:412.f,Y=136.f+(I%10)*31.f;
            const bool MapKeys=Character->Valley.IsValid() && I==17;
            Text(MapKeys?TEXT("M / N / U / Y"):Keys[I],X,Y,1.06f,Gold);
            Text(MapKeys?TEXT("Mapa / trop / zbiór / rząd"):Info[I],X+117,Y,1.02f,Light);
        }
        Text(Character->ConfirmExit?TEXT("Niezapisane zmiany przepadną. Wybierz ponownie, żeby wyjść."):TEXT("Esc    Powrót       |       Strzałki    Wybór       |       Enter    Zatwierdź"),32,457,1.04f,Gold);
        const int32 Hover=Character->PanelHit(true);
        for(int32 I=0;I<2;++I){
            const float X=I?412:32;
            Box(X,502,356,50,Character->MenuSelection==I?FLinearColor(.19,.11,.041):FLinearColor(.04,.07,.07));
            if(Hover==I) Box(X,549,356,3,Gold);
            Text(I?(Character->ConfirmExit?TEXT("Potwierdź wyjście"):TEXT("Wyjdź z gry")):TEXT("Wróć do gry"),X+26,516,1.2f,Light);
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("BuildCheck"))){
            static int32 QAFrames=0;
            ++QAFrames;
            if(QAFrames==5) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("menu.png"),false,false);
            if(QAFrames==12 || QAFrames==20 || QAFrames==30){
                auto* Player=GetOwningPlayerController();
                const FKey Key=QAFrames==12?EKeys::Down:(QAFrames==20 || FParse::Param(FCommandLine::Get(),TEXT("TestQuit")))?EKeys::Enter:EKeys::Escape;
                UE_LOG(LogTemp,Display,TEXT("PauseQA %d choice=%d confirm=%d"),QAFrames,Character->MenuSelection,Character->ConfirmExit);
                Player->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Pressed,1.f,false,0));
                Player->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,IE_Released,0.f,false,0));
            }
        }
        return;
    }

    if(Character->AvatarRow()>=0) {DrawStyle(*Character);return;}
    if(Character->Inventory && Character->IsInventoryOpen()){DrawInventory(*Character);DrawQuickBar(*Character);return;}

    if(Character->bTownPanel && Character->Inventory){DrawMarket(*Character);return;}
    if(Character->Atlas && Character->Valley.IsValid() && !Character->IsBuildMode()){
        if(Character->Workshop && Character->ArmourTab && Character->Inventory){
            const auto& C=*Character;
            const bool SmithMode=C.ArmourTab==4;
            const auto Design=DzExpedition::smith(C.SmithChoice,C.ArmourRow);
            const int32 K=SmithMode?Design.site:DzHabitat::Order[C.RecipeRank],KindId=SmithMode?SurvivalInventory::HistoricalClass(C.SmithChoice):C.ArmourTab-1;
            const float S=FMath::Min(Canvas->SizeX/1050.f,Canvas->SizeY/800.f);
            const float X0=Canvas->SizeX*.5f-400*S,Y0=Canvas->SizeY*.5f-280*S;
            const FLinearColor GoldInk(.99f,.75f,.36f),Paper(.88f,.92f,.89f),Jade(.41f,.93f,.73f);
            const auto BoxAt=[&](float A,float B,float W,float H,FLinearColor Ink){
                LedgerBox(Ink,X0+A*S,Y0+B*S,W*S,H*S);
            };
            const auto Say=[&](float A,float B,const FString& LineText,FLinearColor Ink,float Magnify=1.15f){
                LedgerText(LineText,Ink,X0+A*S,Y0+B*S,nullptr,S*Magnify);
            };
            BoxAt(-30,-44,865,645,FLinearColor(.012f,.026f,.035f,.97f));
            const TCHAR* Families[]={TEXT("LEKKI"),TEXT("ŚREDNI"),TEXT("CIĘŻKI")};
            if(SmithMode)Say(0,-12,FString::Printf(TEXT("%s   /   %s   •   %s"),UTF8_TO_TCHAR(SurvivalInventory::Houses[C.SmithChoice]),
                Families[KindId],UTF8_TO_TCHAR(DzHabitat::Names[K])),GoldInk,1.44f);
            else Say(0,-12,FString::Printf(TEXT("PANCERZ %s   /   %s   •   %d z 10"),Families[KindId],
                UTF8_TO_TCHAR(DzHabitat::Names[K]),C.RecipeRank+1),GoldInk,1.52f);
            Say(0,39,SmithMode?TEXT("V   wróć      ← →   zestaw      ↑ ↓   część      F   zamknij"):TEXT("V   zmień klasę / wróć      ← →   biom      ↑ ↓   część      F   zamknij"),Paper);
            int32 Total=0;
            for(int32 I=0;I<6;++I){
                const auto Id=SmithMode?SurvivalInventory::HistoricalPart(C.SmithChoice,I):DzExpedition::pattern(K,KindId,I).output;
                const int32 GuardPts=SurvivalInventory::Protection(Id);
                Total+=GuardPts;
                const float Top=98.f+I*DzExpedition::RowHeight;
                BoxAt(0,Top,335,43,I==C.ArmourRow?FLinearColor(.09f,.27f,.23f):FLinearColor(.04f,.07f,.08f));
                Say(10,Top+10,UTF8_TO_TCHAR(SurvivalInventory::HarnessName(Id)),Paper);
                Say(276,Top+10,FString::Printf(TEXT("%d%%"),GuardPts),GoldInk);
            }
            const auto Plan=SmithMode?Design.local:DzExpedition::pattern(K,KindId,C.ArmourRow);
            Say(375,93,TEXT("MATERIAŁY     /     posiadasz  •  koszt"),GoldInk);
            int32 LineId=0;
            for(int32 I=0;I<6;++I)if(Plan.cost[I]){
                const int32 Have=C.LocalGoods.stock[K][I];
                const float Top=133+LineId++*35.f;
                Say(375,Top,UTF8_TO_TCHAR(DzLoot::Goods[K][I]),Paper);
                Say(655,Top,FString::Printf(TEXT("%d  /  %d"),Have,Plan.cost[I]),Have>=Plan.cost[I]?Jade:GoldInk);
            }
            bool Supplies=Plan.available(C.LocalGoods,K);
            if(SmithMode){
                const auto IngredientLine=[&](SurvivalInventory::Item Mat,int32 Required){
                    const int32 Have=C.Inventory->RawCount(Mat);
                    const float Top=133+LineId++*35.f;
                    Say(375,Top,USurvivalInventoryComponent::PieceName(Mat)+TEXT(" (plecak)"),Paper);
                    Say(655,Top,FString::Printf(TEXT("%d  /  %d"),Have,Required),Have>=Required?Jade:GoldInk);
                    Supplies=Supplies && Have>=Required;
                };
                IngredientLine(Design.material,Design.units);
                if(Design.gold)IngredientLine(SurvivalInventory::Item::Gold,Design.gold);
            }
            const int32 Extra=SurvivalInventory::SetBonus(DzHabitat::Rank(K));
            Say(375,366,FString::Printf(TEXT("Komplet   %d%%  +  %d%% premii  =  %d%%"),Total,Extra,Total+Extra),Jade);
            Say(375,401,FString::Printf(TEXT("Teraz na postaci   %d%%"),C.Inventory->ArmourGuard()),Paper);
            BoxAt(372,444,433,54,Supplies?FLinearColor(.07f,.32f,.21f):FLinearColor(.17f,.12f,.08f));
            Say(391,459,TEXT("ENTER    Wykonaj część"),Paper,1.26f);
            const auto PaintRow=[&](float Top,int32 Pick,bool Rim){
                Say(0,Top,Rim?TEXT("[ . ]  Zdobienia"):TEXT("[ , ]  Pancerz"),Paper);
                for(int32 J=0;J<=10;++J){
                    const auto& P=SmithMode && !J?DzHarness::finishes[C.SmithChoice]:DzForge::Sets[J?J-1:C.RecipeRank];
                    const uint32 RGB=Rim?P.edge:P.base;
                    if(J==Pick)BoxAt(136+J*18,Top,18,24,Paper);
                    BoxAt(138+J*18,Top+2,14,20,FLinearColor::FromSRGBColor(FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255)));
                }
            };
            PaintRow(392,C.Inventory->FabricIndex(),false);
            PaintRow(433,C.Inventory->TrimIndex(),true);
            const TCHAR* CutNames[]={TEXT("Klasyczny"),TEXT("Sokół"),TEXT("Szogun"),TEXT("Korona"),TEXT("Smok")};
            if(SmithMode)Say(0,465,FString::Printf(TEXT("%d / %d    •    Masa części   %d g"),C.SmithChoice+1,
                SurvivalInventory::HistoricalCount,SurvivalInventory::UnitGrams(Plan.output)),Jade);
            else Say(0,465,FString::Printf(TEXT("[ J ]  Styl stroju   •   %s"),CutNames[C.Inventory->ArmourCutIndex()]),Jade);
            Say(0,498,TEXT("Backspace   kolory domyślne"),GoldInk);
            Say(0,537,TEXT("‹   Wróć do warsztatu"),Paper);
            Say(355,538,C.WorkshopNote,Jade,.98f);
            return;
        }
        DrawValley(*Character);
        if(Character->Workshop)LedgerText(TEXT("V   /   Pancerze i kolory       4 × V   /   Średniowiecze"),FLinearColor::White,25,24,nullptr,1.2f);
        return;
    }
    const FSurvivalVitals Data = Character->Vitals->GetVitals();
    if(Character->GetNetMode()==NM_Standalone && Data.Health>0 && !Character->IsBuildMode() &&
       !Character->bJournalOpen && !Character->RidingDemo && !Character->bClimbing){
        const auto& Power=Character->RacePower;
        const double Now=GetWorld()->GetTimeSeconds();
        const bool Active=Power.until>Now;
        const FString State=Active?FString::Printf(TEXT("aktywna %d s"),FMath::CeilToInt(float(Power.until-Now))):
            Power.ready>Now?FString::Printf(TEXT("%d s"),FMath::CeilToInt(float(Power.ready-Now))):FString(TEXT("gotowa"));
        LedgerBox(DzTree::Shadow,288,15,295,29);
        LedgerText(FString::Printf(TEXT("T   %s   •   %s"),RaceSkill(Power.kind),*State),Active?DzTree::Gold:DzTree::Bone,296,20,nullptr,.94f);
    }
    if(Character->Inventory && Character->OutsideView() && !Character->RidingDemo && !Character->bClimbing &&
        !Character->bJournalOpen && !Character->IsBuildMode() && !Character->BeltPointer && Character->Valley.IsValid()){
        // Leave the central silhouette and the ground around both feet clear.
        LedgerBox(DzTree::Shadow,17,15,262,94);
        DrawVital(TEXT("Zdrowie"), Data.Health, 24.f, FLinearColor(.98f,.27f,.18f));
        DrawVital(TEXT("Energia"), Data.Stamina, 52.f, FLinearColor(.35f,.86f,.69f));
        LedgerText(Character->GetToolName(),DzTree::Gold,26,81);
        if(Character->DuelTarget.IsValid() || Character->DefeatView>0 || Character->PlayerFall.active) DrawDuel(*Character);
        else if(Character->Attack.Mode==DzCombat::Phase::Draw){
            const auto Power=FMath::Clamp(Character->Attack.Power,0.f,1.f);
            LedgerBox(DzTree::Shadow,17,111,262,39);
            LedgerText(FString::Printf(TEXT("Naciąg   %d%%"),FMath::RoundToInt(100*Power)),DzTree::Bone,26,114);
            LedgerBox(DzTree::Gold,26,138,244*Power,4);
        }
        if(!Character->DuelTarget.IsValid()){
            auto Hint=Character->GetHarvestPrompt();
            if(Hint.IsEmpty() && Character->Inventory->NoticeFresh())Hint=Character->Inventory->GetNotice();
            if(!Hint.IsEmpty()){
                const float W=FMath::Min(640.f,Canvas->SizeX-32.f);
                LedgerBox(DzTree::Shadow,17,Canvas->SizeY-48,W,30);
                LedgerText(Hint,DzTree::Bone,26,Canvas->SizeY-43,nullptr,FMath::Min(1.f,(W-20.f)/(8.f*Hint.Len())));
            }
        }
        return;
    }
    if(!Character->BuildPointer()){
    LedgerBox(DzTree::Shadow,17,15,262,123);
    LedgerBox(FLinearColor(.01f,.018f,.02f,.91f),17,141,347,49);
    LedgerText(TEXT("Alt  Pasek    Insert  Bohater    Shift + F2  Targ"),DzTree::Gold,24,165,nullptr,.94f);
    DrawVital(TEXT("Zdrowie"), Data.Health, 25.f, FLinearColor(0.98f, 0.27f, 0.18f));
    DrawVital(TEXT("Sytość"), Data.Hunger, 53.f, FLinearColor(0.85f, 0.56f, 0.12f));
    DrawVital(TEXT("Nawodnienie"), Data.Thirst, 81.f, FLinearColor(0.10f, 0.47f, 0.87f));
    DrawVital(TEXT("Energia"), Data.Stamina, 109.f, FLinearColor(0.35f, 0.86f, 0.69f));
    /** Display the replicated world clock alongside the existing survival bars. */
    for (TActorIterator<ASurvivalClimateDirector> It(GetWorld()); It; ++It)
    {
        const FSurvivalClimateView Climate = It->GetClimate();
        const int32 Hour = FMath::FloorToInt(Climate.Hour);
        const int32 Minute = FMath::FloorToInt((Climate.Hour - Hour) * 60.f);
        // Localize display strings only. Gameplay depends on the original weather IDs.
        const TCHAR* SeasonName=Climate.Season==FName(TEXT("winter"))?TEXT("Zima"):
            Climate.Season==FName(TEXT("spring"))?TEXT("Wiosna"):Climate.Season==FName(TEXT("autumn"))?TEXT("Jesień"):TEXT("Lato");
        const TCHAR* WeatherName=Climate.Weather==FName(TEXT("rain"))?TEXT("Deszcz"):
            Climate.Weather==FName(TEXT("snow"))?TEXT("Śnieg"):Climate.Weather==FName(TEXT("cloud"))?TEXT("Chmury"):
            Climate.Weather==FName(TEXT("wind"))?TEXT("Wiatr"):Climate.Weather==FName(TEXT("heat"))?TEXT("Upał"):TEXT("Słońce");
        LedgerText(FString::Printf(TEXT("Rok %d | Dzień %d/40 | %02d:%02d | %s | %s"),
            Climate.Year, Climate.DayOfYear, Hour, Minute, SeasonName,WeatherName), FLinearColor(0.78f, 0.87f, 0.92f), 24.f, 145.f);
        break;
    }
    }
    if(Character->Inventory) {
        if(Character->IsInventoryOpen()) DrawInventory(*Character);
        else {
            if(Character->IsBuildMode()){

                static const TCHAR* Names[]={TEXT("Podłoga"),TEXT("Ściana"),TEXT("Płot"),TEXT("Mur kamienny"),TEXT("Drzwi"),TEXT("Dach"),TEXT("Pole"),TEXT("Magazyn"),TEXT("Łóżko"),TEXT("Studnia"),TEXT("Targ"),TEXT("Warsztat"),TEXT("Zagroda"),TEXT("Palenisko"),TEXT("Ściana z oknem"),TEXT("Półścianka"),TEXT("Przejście"),TEXT("Krata"),TEXT("Filar"),TEXT("Posadzka"),TEXT("Okno w murze"),TEXT("Niski mur"),TEXT("Brama"),TEXT("Drzwi w murze"),TEXT("Blanki"),TEXT("Palisada"),TEXT("Stół"),TEXT("Ława"),TEXT("Krzesło"),TEXT("Regał"),TEXT("Stojak"),TEXT("Koryto"),TEXT("Stos drewna"),TEXT("Donica"),TEXT("Suszarnia"),TEXT("Wózek"),TEXT("Świecznik"),TEXT("Dywan"),TEXT("Chorągiew"),TEXT("Amfora"),TEXT("Mozaika"),TEXT("Obelisk"),TEXT("Misa"),TEXT("Tron"),TEXT("Totem")};
                static const TCHAR* Notes[]={TEXT("Ustaw na ziemi lub przy płycie."),TEXT("Celuj w krawędź podłogi."),TEXT("Wyznacza granicę osady."),TEXT("Podpora z kamienia."),TEXT("E otwiera lub zamyka drzwi."),TEXT("Wymaga ściany lub drzwi."),TEXT("Postaw na wolnej ziemi."),TEXT("Przechowuj zapasy osady."),TEXT("Miejsce dla mieszkańca."),TEXT("Źródło wody dla osady."),TEXT("Miejsce wymiany towarów."),TEXT("Stanowisko obróbki drewna."),TEXT("Miejsce dla zwierząt."),TEXT("Przygotowanie posiłków."),TEXT("Przepuszcza światło. Oprzyj dach na górnej belce."),TEXT("Niska przegroda do podziału wnętrza. Nie podpiera dachu."),TEXT("Otwarta rama między izbami. Nadproże podtrzymuje dach."),TEXT("Przegroda z pionowych listew. Pozwala patrzeć na zewnątrz."),TEXT("Podpiera dach w środku pomieszczenia. Ustaw na płycie."),TEXT("Kamienna podstawa domu. Łączy się z drewnianą podłogą."),TEXT("Kamienny mur z otworem okiennym i szerokim parapetem."),TEXT("Wyznacza dziedziniec bez zasłaniania widoku."),TEXT("Szerokie przejście z kamiennym nadprożem. Bez skrzydła drzwi."),TEXT("Drewniane skrzydło w kamiennej ramie. Naciśnij E przy framudze."),TEXT("Osłona z prześwitami. Ustaw przy krawędzi płyty."),TEXT("Wysoka przegroda z bali do ogrodzenia osady."),TEXT("Długi stół z desek do wspólnej izby."),TEXT("Niska drewniana ława bez oparcia."),TEXT("Krzesło z wysokim oparciem. Obróć je w stronę stołu."),TEXT("Cztery półki do wystroju izby. Nie ma osobnego ekwipunku."),TEXT("Drewniana rama z poprzeczkami i uchwytami. Element wystroju."),TEXT("Drewniane koryto do ustawienia przy zagrodzie."),TEXT("Bale ułożone na legarach. Ozdoba obejścia."),TEXT("Podwyższona skrzynia ogrodowa. Do uprawy służy pole."),TEXT("Rama z poprzeczkami do wystroju podwórza."),TEXT("Wózek gospodarski z dyszlem. Dekoracja stała."),TEXT("Trzy świece oświetlają izbę. Schowaj młotek i naciśnij E przy świeczniku."),TEXT("Tkany chodnik z ozdobną bordiurą do przykrycia podłogi."),TEXT("Wolnostojący sztandar do oznaczenia wejścia do osady."),TEXT("Gliniane naczynie z uchwytami. Pełni funkcję dekoracyjną."),TEXT("Dwubarwna rozeta na kamiennej podstawie."),TEXT("Smukły pomnik z ozdobnym zwieńczeniem."),TEXT("Ozdobna misa na cokole do ogrodu lub na dziedziniec."),TEXT("Ozdobne siedzisko do sali przyjęć. Element wystroju."),TEXT("Rzeźbiony znak na skraju osady.")};
                static_assert(UE_ARRAY_COUNT(Names)==int(SurvivalBuild::Piece::Count));
                FDZPanel G(Canvas->SizeX,Canvas->SizeY);
                if(!Character->BuildPointer()) G.X=(Canvas->SizeX-960*G.S)*.5f;
                const auto* Inv=Character->Inventory.Get();
                const FLinearColor Ink(.014,.022,.021,.975),Paper(.98,.94,.81),Gold(.99,.66,.23),Muted(.60,.66,.59),Jade(.32,.89,.60),Rust(1,.34,.20);
                const auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
                    LedgerBox(Color,G.X+X*G.S,G.Y+Y*G.S,W*G.S,H*G.S);
                };
                const auto Label=[&](float X,float Y,FString Msg,float Size,FLinearColor Color){
                    LedgerText(Msg,Color,G.X+X*G.S,G.Y+Y*G.S,nullptr,Size*G.S);
                };
                const auto Line=[&](float X,float Y,float U,float V,FLinearColor Color){
                    DrawLine(G.X+X*G.S,G.Y+Y*G.S,G.X+U*G.S,G.Y+V*G.S,Color,1.5f*G.S);
                };
                static const TCHAR* Finishes[]={TEXT("Bazowy"),TEXT("Glina"),TEXT("Drewno"),TEXT("Kamień"),TEXT("Miedź"),TEXT("Żelazo"),TEXT("Złoto")};
                static const TCHAR* GradeNames[]={TEXT("Wariant bazowy"),TEXT("I   /   Glina"),TEXT("II   /   Drewno"),TEXT("III   /   Kamień"),TEXT("IV   /   Miedź"),TEXT("V   /   Żelazo"),TEXT("VI   /   Złocone detale")};
                const auto Supply=[](SurvivalInventory::Item I){
                    using T=SurvivalInventory::Item;
                    switch(I){
                        case T::Wood:return TEXT("Drewno");
                        case T::Stone:return TEXT("Kamień");
                        case T::Bark:return TEXT("Kora");
                        case T::CopperOre:return TEXT("Ruda miedzi");
                        case T::IronOre:return TEXT("Ruda żelaza");
                        case T::Clay:return TEXT("Glina");
                        case T::Gold:return TEXT("Złoto");
                        default:return TEXT("?");
                    }
                };
                if(!Character->BuildPointer() && !Character->Removing && SurvivalBuild::Slab(Character->BuildPiece)){
                    FString Costs;
                    for(int K=0;K<3;++K){
                        const auto Cost=SurvivalBuild::Price(Character->BuildPiece,Character->BuildFinish,K);
                        if(Cost.Amount) Costs+=FString::Printf(TEXT(" %d × %s"),Cost.Amount*Character->Strip,Supply(Cost.Material));
                    }
                    LedgerBox(FLinearColor(.025f,.032f,.024f,.94f),Canvas->SizeX*.5f-210,24,420,32);
                    LedgerText(FString::Printf(TEXT("Y   Rząd %d / 3     %d m²    |   %s"),Character->Strip,4*Character->Strip,*Costs),FLinearColor(.96f,.81f,.46f),Canvas->SizeX*.5f-198,32);
                }
                const auto* Aim=Character->AimedPiece();
                if(Character->BuildPointer()){
                    const int32 Hover=Character->PanelHit(false);
                    const int32 Focus=Character->FocusRecipe;
                    const int32 Group=Character->PageIndex;
                    if(LoadedFinish!=Character->BuildFinish){
                        LoadedFinish=Character->BuildFinish;
                        IconSheet=nullptr;
                        TArray<uint8> Raw;
                        if(FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/FString::Printf(TEXT("Catalogue%d.bgra"),LoadedFinish))) && Raw.Num()==896*896*4){
                            IconSheet=UTexture2D::CreateTransient(896,896,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(Raw.GetData(),Raw.Num()));
                            if(IconSheet){
                                IconSheet->NeverStream=true;
                                IconSheet->SRGB=true;
                                IconSheet->Filter=TF_Bilinear;
                                IconSheet->UpdateResource();
                                UE_LOG(LogTemp,Display,TEXT("CatalogueQA loaded 45 icons"));
                            }
                        }
                    }
                    const auto CenterText=[&](float CX,float TY,FString Msg,float Size,float MaxW,FLinearColor C){
                        float TW=0,TH=0;
                        GetTextSize(Msg,TW,TH,nullptr,1.f);
                        const float K=FMath::Min(Size,MaxW/FMath::Max(1.f,TW));
                        Label(CX-TW*K*.5f,TY,Msg,K,C);
                    };
                    LedgerBox(FLinearColor(0,0,0,.24),0,0,Canvas->SizeX,Canvas->SizeY);
                    Box(4,6,460,531,FLinearColor(0,0,0,.32));
                    Box(0,0,460,531,Ink);
                    Box(0,0,460,2,Gold);
                    Label(17,14,TEXT("Budowanie"),1.52f,Paper);
                    Label(191,23,TEXT("45  PROJEKTÓW"),.87f,Muted);
                    if(Hover==110) Box(410,9,38,38,FLinearColor(.32,.08,.04));
                    Line(423,22,436,35,Paper);Line(423,35,436,22,Paper);
                    const TCHAR* Pages[]={TEXT("Dom"),TEXT("Obrona"),TEXT("Wnętrza"),TEXT("Wieś"),TEXT("Ozdoby")};
                    for(int32 I=0;I<5;++I){
                        const auto X=16+I*86;
                        Box(X,57,83,34,Group==I?FLinearColor(.17,.089,.028):Hover==100+I?FLinearColor(.075,.106,.091):FLinearColor(.032,.047,.044));
                        if(Group==I) Box(X,89,83,2,Gold);
                        CenterText(X+41,65,Pages[I],1.f,79,Group==I?Gold:Paper);
                    }
                    const FLinearColor Tones[]={Muted,FLinearColor(.85,.28,.1),FLinearColor(.75,.4,.16),FLinearColor(.64,.68,.72),FLinearColor(.98,.44,.17),FLinearColor(.42,.58,.73),Gold};
                    for(int32 I=0;I<7;++I){
                        const auto X=16+62*I;
                        const bool Active=Character->BuildFinish==I;
                        Box(X,100,60,37,Active?FLinearColor(.097,.107,.087):Hover==120+I?FLinearColor(.08,.091,.088):FLinearColor(.021,.036,.034));
                        Box(X,100,60,Active?4:2,Tones[I]);
                        CenterText(X+30,112,Finishes[I],.94f,56,Active?Paper:Muted);
                    }
                    int32 Slot=0;
                    for(int32 I=0;I<9;++I){
                        const int32 Id=FDZPanel::Recipe(Group,I);
                        const float X=16+I%3*144,Y=149+I/3*110;
                        const int32 Num=Character->Affordable(Id);
                        const bool Active=Focus==Id;
                        if(Active){Slot=I;Box(X-1,Y-1,138,105,Gold);}
                        Box(X,Y,136,103,Active?FLinearColor(.096,.065,.028):FLinearColor(.035,.049,.048));
                        if(IconSheet){
                            const float U=(Id%7*128+1)/896.f,V=(Id/7*128+1)/896.f;
                            DrawTexture(IconSheet.Get(),G.X+(X+28)*G.S,G.Y+(Y+1)*G.S,80*G.S,80*G.S,U,V,126/896.f,126/896.f,FLinearColor::White,BLEND_Translucent);
                        }
                        Box(X+108,Y+5,23,18,FLinearColor(.01,.015,.013,.88));
                        CenterText(X+119,Y+6,FString::FromInt(Num),.88f,22,Num?Jade:Rust);
                        CenterText(X+68,Y+80,Names[Id],1.02f,128,Active?Gold:Paper);
                    }
                    Label(16,491,TEXT("Enter   Wybór     Strzałki   Lista     Q   Materiał     F   Wróć"),.99f,Muted);
                    // The tooltip follows the active row and never covers another available project.
                    if(Character->PlanKeyboard || (Hover>=0 && Hover<int32(SurvivalBuild::Piece::Count))){
                        const float TipX=476,TipY=FMath::Clamp(149.f+Slot/3*110-69,12.f,242.f);
                        Box(TipX+4,TipY+6,308,271,FLinearColor(0,0,0,.32));
                        Box(TipX,TipY,308,271,Ink);Box(TipX,TipY,3,271,Gold);
                        Label(TipX+19,TipY+12,Names[Focus],1.32f,Paper);
                        Label(TipX+19,TipY+40,GradeNames[Character->BuildFinish],.91f,Tones[Character->BuildFinish]);
                        const int MaxHP=SurvivalBuild::Strength(static_cast<SurvivalBuild::Piece>(Focus),Character->BuildFinish);
                        Label(TipX+213,TipY+40,FString::Printf(TEXT("%d HP"),MaxHP),.94f,Paper);
                        TArray<FString> Words;
                        FString(Notes[Focus]).ParseIntoArrayWS(Words);
                        FString Row;
                        float Offset=TipY+64;
                        for(const auto& Word:Words){
                            FString Next=Row.IsEmpty()?Word:Row+TEXT(" ")+Word;
                            float TW=0,TH=0;GetTextSize(Next,TW,TH,nullptr,1.f);
                            if(TW>270 && !Row.IsEmpty()){Label(TipX+19,Offset,Row,1.f,Muted);Offset+=19;Row=Word;}
                            else Row=Next;
                        }
                        Label(TipX+19,Offset,Row,1.f,Muted);
                        Box(TipX+19,TipY+123,270,1,FLinearColor(.15,.16,.13));
                        Label(TipX+19,TipY+130,TEXT("MATERIAŁY"),.85f,Gold);
                        Label(TipX+156,TipY+130,TEXT("ZAPAS  /  KOSZT"),.85f,Gold);
                        const auto Cost=[&](SurvivalBuild::Recipe Price,float TY){
                            if(!Price.Amount) return;
                            const int32 Stock=Inv->CountItem(static_cast<ESurvivalItem>(Price.Material));
                            Label(TipX+19,TipY+TY,Supply(Price.Material),1.02f,Paper);
                            Label(TipX+156,TipY+TY,FString::Printf(TEXT("%d / %d"),Stock,Price.Amount),1.02f,Stock>=Price.Amount?Jade:Rust);
                        };
                        const auto Kind=static_cast<SurvivalBuild::Piece>(Focus);
                        int32 RowY=155;
                        for(int32 J=0;J<3;++J){
                            const auto R=SurvivalBuild::Price(Kind,Character->BuildFinish,J);
                            if(R.Amount){Cost(R,RowY);RowY+=21;}
                        }
                        const int32 Num=Character->Affordable(Focus);
                        Label(TipX+19,TipY+232,Num?FString::Printf(TEXT("Możesz postawić   x %d"),Num):FString(TEXT("Brak materiałów")),1.03f,Num?Jade:Rust);
                    }
                    return;
                }

                const int Id=int(Character->SelectedProject());
                const int Num=Character->Affordable(Id);
                const float Y=Canvas->SizeY-105*G.S;
                LedgerBox(Ink,G.X,Y,960*G.S,90*G.S);
                LedgerBox(Character->Removing?Rust:Gold,G.X,Y,5*G.S,90*G.S);
                const FString Title=Character->Removing?FString::Printf(TEXT("ROZBIÓRKA    /    %s"),Aim?Names[int(Aim->GetPiece())]:TEXT("Wskaż swoją konstrukcję")):
                    FString::Printf(TEXT("BUDOWA    /    %s    /    %s     x %d"),Names[Id],Finishes[Character->BuildFinish],Num);
                LedgerText(Title,Character->Removing?Rust:Num?Gold:Rust,G.X+22*G.S,Y+12*G.S,nullptr,1.22f*G.S);
                LedgerText(TEXT("F    Katalog"),Paper,G.X+810*G.S,Y+12*G.S,nullptr,1.22f*G.S);
                LedgerText(Character->GetBuildHint(),Paper,G.X+22*G.S,Y+52*G.S,nullptr,1.07f*G.S);
                if(Aim){
                    const auto Piece=Aim->GetPiece();
                    const int Finish=Aim->Surface(),Limit=SurvivalBuild::Strength(Piece,Finish);
                    const int Left=Limit-Aim->Wear;
                    const FLinearColor Tone=Left*3<=Limit?Rust:Aim->Wear?Gold:Jade;
                    const float Top=Y-98*G.S;
                    LedgerBox(Ink,G.X,Top,600*G.S,60*G.S);
                    LedgerBox(Tone,G.X,Top,4*G.S,60*G.S);
                    LedgerText(FString::Printf(TEXT("%s   /   %s"),Names[int(Piece)],Finishes[Finish]),Paper,G.X+16*G.S,Top+7*G.S,nullptr,1.05f*G.S);
                    LedgerBox(FLinearColor(.07,.09,.08),G.X+16*G.S,Top+39*G.S,218*G.S,6*G.S);
                    LedgerBox(Tone,G.X+16*G.S,Top+39*G.S,218*G.S*Left/Limit,6*G.S);
                    LedgerText(FString::Printf(TEXT("%d / %d HP"),Left,Limit),Tone,G.X+249*G.S,Top+31*G.S,nullptr,1.f*G.S);
                    const auto Core=SurvivalBuild::Price(Piece,Finish,0).Material;
                    const int Stock=Inv->CountItem(ESurvivalItem(Core));
                    LedgerText(Aim->Wear?TEXT("H   Napraw"):TEXT("Pełna wytrzymałość"),Aim->Wear?Gold:Jade,G.X+391*G.S,Top+7*G.S,nullptr,1.05f*G.S);
                    if(Aim->Wear) LedgerText(FString::Printf(TEXT("%s   %d / 1"),Supply(Core),Stock),Stock?Paper:Rust,G.X+391*G.S,Top+31*G.S,nullptr,1.f*G.S);
                }
                if(Inv->NoticeFresh()){
                    LedgerBox(Ink,G.X,Y-33*G.S,600*G.S,28*G.S);
                    LedgerText(Inv->GetNotice(),Gold,G.X+16*G.S,Y-27*G.S,nullptr,1.f*G.S);
                }
                LedgerBox(Paper,Canvas->SizeX*.5f-6,Canvas->SizeY*.5f,13,1);
                LedgerBox(Paper,Canvas->SizeX*.5f,Canvas->SizeY*.5f-6,1,13);
                return;
            }
            if(Character->Valley.IsValid()){
                DrawValley(*Character);
                if(Character->Atlas) return;
            }
            DrawStory(*Character);
            DrawTracker(*Character);
            DrawHuntLevels(*Character,false);
            DrawDuel(*Character);

            const auto* Pack=Character->Inventory.Get();
            // Only draw actual transfers on the world HUD. Stack upwards from the hint.
            const auto Layout=DzFieldUI::Combat(Canvas->SizeX,Canvas->SizeY,Character->BeltPointer,Character->GearHistory.Num());
            const float Bottom=Layout.HintBottom;
            if(GetWorld()->GetTimeSeconds()<Character->GearUntil){
                const float Z=Layout.Scale;
                for(int32 Row=0;Row<Character->GearHistory.Num();++Row){
                    const float Y=Layout.FirstRow+Row*DzFieldUI::CombatLayout::Step*Z;
                    const float H=DzFieldUI::CombatLayout::RowHeight*Z;
                    const bool Last=Row+1==Character->GearHistory.Num();
                    const auto Tint=Last?DzTree::Gold:DzTree::Bone;
                    LedgerBox(DzTree::Shadow,16,Y,420*Z,H);
                    LedgerBox(Last?DzTree::Gold:DzTree::Wire,16,Y,3*Z,H);
                    if(LoadSkillAtlas()){
                        DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,16,Y,Z};
                        B.Text(Character->GearHistory[Row],12,3,16,Tint,0,0,396);
                    }else LedgerText(Character->GearHistory[Row],Tint,16+12*Z,Y+3*Z,nullptr,Z);
                }
            }
            const float Width=FMath::Min(620.f,Canvas->SizeX-32.f);
            LedgerBox(FLinearColor(.025f,.017f,.012f,.85f),16,Bottom-52,Width,50);
            const FString Hint=Character->IsBuildMode()?Character->GetBuildHint():
                FString::Printf(TEXT("%s   |   9 Narzędzie   0 Ręce   B Buduj   Tab Plecak   F Użyj   |   %.1f / 30 kg"),*Character->GetToolName(),Pack->GetWeight()/1000.f);
            LedgerText(Hint,FLinearColor(.98f,.87f,.68f),24,Bottom-49,nullptr,.94f);
            if(Pack->NoticeFresh()) LedgerText(Pack->GetNotice(),FLinearColor(.94f,.77f,.39f),24,Bottom-27,nullptr,.95f);
            DrawQuickBar(*Character);
            const FString Prompt=Character->GetHarvestPrompt();
            if(!Prompt.IsEmpty()) {
                float TW=0,TH=0;
                GetTextSize(Prompt,TW,TH,nullptr,1.f);
                const float PX=(Canvas->SizeX-TW)*.5f,PY=Canvas->SizeY*.5f+22.f;
                LedgerBox(FLinearColor(.025f,.018f,.012f,.89f),PX-11,PY-5,TW+22,TH+12);
                LedgerText(Prompt,FLinearColor(1.f,.9f,.65f),PX,PY);
            }
            const float X=Canvas->SizeX*0.5f,Y=Canvas->SizeY*0.5f;
            if(Character->BuildPointer()) return;
            LedgerBox(FLinearColor::White,X-5.f,Y,11.f,1.f);
            LedgerBox(FLinearColor::White,X,Y-5.f,1.f,11.f);
        }
    }
}

/** Displays current chapter progress and learned skills without pausing the world. */
void ASurvivalHUD::DrawStory(const ASurvivalCharacter& Character)
{
    const auto* Inv=Character.Inventory.Get();
    if(!Inv || !Canvas) return;
    const auto& Story=Inv->GetStory();
    const bool FreePlay=Story.GetMode()==SurvivalStory::Mode::Sandbox;
    const float W=FMath::Min(390.f,FreePlay?Canvas->SizeX*.5f-222.f:Canvas->SizeX*.42f);
    const float X=Canvas->SizeX-W-20.f,Y=24.f;
    if(W<170.f) return;
    const float Scale=FMath::Min(1.f,W/350.f);
    const auto Step=Story.GetStage();
    const bool Expanded=Character.IsJournalOpen();
    if(FreePlay) {
        LedgerBox(FLinearColor(.043f,.029f,.019f,.90f),X,Y,W,65.f);
        LedgerText(TEXT("Swobodna gra   |   K  Zbrojownia"),FLinearColor(.96f,.79f,.43f),X+10.f,Y+10.f,nullptr,Scale);
        LedgerText(TEXT("Wszystkie przepisy. Fabuła wróci po restarcie."),FLinearColor::White,X+10.f,Y+33.f,nullptr,.86f*Scale);
        return;
    }
    const float H=Expanded?FMath::Min(475.f,Canvas->SizeY-95.f):155.f;
    if(H<145.f) return;
    LedgerBox(FLinearColor(.043f,.029f,.019f,.94f),X,Y,W,H);
    LedgerBox(FLinearColor(.55f,.42f,.20f),X,Y,3.f,H);
    Stamp(21,X+W-26,Y+19,40,DzTree::Gold);
    LedgerText(SurvivalStory::IsChapterThree(Step)?TEXT("Rozdział III   •   Osada"):SurvivalStory::IsChapterTwo(Step)?TEXT("Rozdział II   •   Rzemiosło"):TEXT("Rozdział I   •   Pierwsze kroki"),FLinearColor(.91f,.77f,.43f),X+11.f,Y+8.f,nullptr,Scale);
    LedgerText(UTF8_TO_TCHAR(SurvivalStory::Title(Step)),FLinearColor::White,X+11.f,Y+30.f,nullptr,Scale);
    LedgerText(UTF8_TO_TCHAR(SurvivalStory::Objective(Step)),FLinearColor(.80f,.88f,.84f),X+11.f,Y+51.f,nullptr,.90f*Scale);
    FString Detail;
    if(Step==SurvivalStory::Stage::Gather) {
        Detail=FString::Printf(TEXT("Drewno %d/%d | Kora %d/%d"),
            FMath::Min(Inv->CountItem(ESurvivalItem::Wood),SurvivalStory::WoodGoal),SurvivalStory::WoodGoal,
            FMath::Min(Inv->CountItem(ESurvivalItem::Bark),SurvivalStory::BarkGoal),SurvivalStory::BarkGoal);
    } else if(SurvivalStory::NeedsMentor(Step)) {
        FVector Mentor;
        if(Character.GetMentorLocation(Mentor)) {
            const FVector Offset=Mentor-Character.GetActorLocation();
            const auto* PC=GetOwningPlayerController();
            const FRotator Yaw(0,PC?PC->GetControlRotation().Yaw:Character.GetActorRotation().Yaw,0);
            const FVector Forward=Yaw.RotateVector(FVector::ForwardVector),Right=Yaw.RotateVector(FVector::RightVector);
            const double F=FVector::DotProduct(Offset,Forward),R=FVector::DotProduct(Offset,Right);
            const TCHAR* Direction=FMath::Abs(F)>=FMath::Abs(R)?(F>=0?TEXT("przed tobą"):TEXT("za tobą")):(R>=0?TEXT("w prawo"):TEXT("w lewo"));
            Detail=FString::Printf(TEXT("Mentor: %.1f m | %s"),Offset.Size2D()/100.,Direction);
            const FVector Projected=Project(Mentor+FVector(0,0,198));
            if(Projected.Z>0.f && Projected.X>36.f && Projected.X<Canvas->SizeX-36.f && Projected.Y>10.f && Projected.Y<Canvas->SizeY-30.f)
            {
                LedgerBox(FLinearColor(.025f,.019f,.012f,.82f),Projected.X-36.f,Projected.Y-3.f,72.f,20.f);
                LedgerText(TEXT("MENTOR"),FLinearColor(.98f,.80f,.38f),Projected.X-25.f,Projected.Y,nullptr,.90f);
            }
        } else Detail=TEXT("Mentor missing - place NPC or use F9 sandbox.");
    } else if(Step==SurvivalStory::Stage::CraftHammer) {
        Detail=FString::Printf(TEXT("Kamień %d/2 | Gałąź %d/1 | Lina %d/1"),
            FMath::Min(Inv->CountItem(ESurvivalItem::Stone),2),FMath::Min(Inv->CountItem(ESurvivalItem::Branch),1),FMath::Min(Inv->CountItem(ESurvivalItem::Rope),1));
    } else if(Step==SurvivalStory::Stage::BuildWorkshop) {
        Detail=FString::Printf(TEXT("Drewno %d/8 | Kamień %d/4"),
            FMath::Min(Inv->CountItem(ESurvivalItem::Wood),8),FMath::Min(Inv->CountItem(ESurvivalItem::Stone),4));
    } else if(Step==SurvivalStory::Stage::ExpeditionOre) {
        Detail=FString::Printf(TEXT("Żelazo %d/2 | Miedź %d/2"),
            FMath::Min(Inv->CountItem(ESurvivalItem::IronOre),2),FMath::Min(Inv->CountItem(ESurvivalItem::CopperOre),2));
    } else Detail=FString::Printf(TEXT("Ukończone cele: %d / %d"),SurvivalStory::JournalProgress(Step),
        SurvivalStory::JournalEnd(Step)-SurvivalStory::JournalFirst(Step));
    LedgerText(Detail,FLinearColor(.84f,.92f,.65f),X+11.f,Y+74.f,nullptr,.88f*Scale);
    LedgerText(TEXT("J Dziennik | Insert Bohater | F9 Sandbox | K Zbrojownia"),FLinearColor(.66f,.74f,.72f),X+11.f,Y+99.f,nullptr,.83f*Scale);
    const auto& Stats=Inv->HeroStats();
    if(!Expanded){
        LedgerText(FString::Printf(TEXT("Poziom %d    •    Punkty %d    •    Pasywne %d"),Stats.Level(),Stats.Free(),Stats.Passive()),DzTree::Gold,X+11,Y+124,nullptr,.95f*Scale);
        return;
    }
    const float Room=H-140.f;
    const int32 Rows=SurvivalStory::JournalEnd(Step)-SurvivalStory::JournalFirst(Step)+
        static_cast<int32>(SurvivalStory::Skill::Count)+2;
    const float Row=FMath::Min(22.f,Room/FMath::Max(1,Rows));
    float Line=Y+123.f;
    LedgerText(TEXT("CELE"),FLinearColor(.90f,.77f,.46f),X+11.f,Line,nullptr,.85f*Scale);Line+=Row;
    for(int32 I=SurvivalStory::JournalFirst(Step);I<SurvivalStory::JournalEnd(Step);++I) {
        const auto Target=static_cast<SurvivalStory::Stage>(I);
        const bool Done=Story.Completed(Target),Active=Target==Step;
        const FString Text=FString(Done?TEXT("[x] "):Active?TEXT("> "):TEXT("[ ] "))+UTF8_TO_TCHAR(SurvivalStory::Title(Target));
        LedgerText(Text,Done?FLinearColor(.52f,.80f,.55f):Active?FLinearColor::White:FLinearColor(.52f,.59f,.59f),X+11.f,Line,nullptr,.83f*Scale);
        Line+=Row;
    }
    LedgerText(TEXT("WIEDZA"),FLinearColor(.90f,.77f,.46f),X+11.f,Line,nullptr,.85f*Scale);Line+=Row;
    for(int32 I=0;I<static_cast<int32>(SurvivalStory::Skill::Count);++I) {
        const auto Skill=static_cast<SurvivalStory::Skill>(I);const bool Learned=Story.Knows(Skill);
        LedgerText(FString(Learned?TEXT("[x] "):TEXT("[ ] "))+UTF8_TO_TCHAR(SurvivalStory::SkillName(Skill)),
            Learned?FLinearColor(.52f,.80f,.55f):FLinearColor(.52f,.59f,.59f),X+11.f,Line,nullptr,.83f*Scale);
        Line+=Row;
    }
}

/** Uses the same cell geometry for selection and rendering. */
int32 ASurvivalHUD::InventorySlotAt(float X,float Y) const
{
    if(!bGridVisible || CellW<=0.f || CellH<=0.f || X<GridX || Y<GridY) return -1;
    const int32 Col=FMath::FloorToInt((X-GridX)/CellW);
    const int32 Row=FMath::FloorToInt((Y-GridY)/CellH);
    if(Col<0 || Col>=4 || Row<0 || Row>=3) return -1;
    return Row*4+Col;
}

/** Resolves and caches optional generated inventory icons once per HUD. */
UTexture2D* ASurvivalHUD::GetItemIcon(int32 ItemID)
{
    if(ItemID<=0) return nullptr;
    if(SurvivalInventory::Harness(SurvivalInventory::Item(ItemID)))
        return GetItemIcon(12+SurvivalInventory::HarnessPart(SurvivalInventory::Item(ItemID)));
    if(SurvivalInventory::LocalShield(SurvivalInventory::Item(ItemID)))return GetItemIcon(int32(ESurvivalItem::WoodenShield));
    if(SurvivalInventory::LocalBow(SurvivalInventory::Item(ItemID)))return GetItemIcon(int32(ESurvivalItem::HuntingBow));
    if(SurvivalInventory::LocalMail(SurvivalInventory::Item(ItemID)))return GetItemIcon(int32(ESurvivalItem::FiberVest));
    if(SurvivalInventory::LocalWeapon(SurvivalInventory::Item(ItemID))){
        constexpr int Icons[]={11,25,23,27,11,22,25,23,27,22};
        return GetItemIcon(Icons[ItemID-46]);
    }
    if(SurvivalInventory::OrcGear(SurvivalInventory::Item(ItemID)))return GetItemIcon(int32(ESurvivalItem::FiberVest));
    if(ItemID==int32(ESurvivalItem::WarChain)) return GetItemIcon(int32(ESurvivalItem::StoneMace));
    if(ItemID==int32(ESurvivalItem::Gold)) return GetItemIcon(int32(ESurvivalItem::CopperOre));
    if(ItemID==int32(ESurvivalItem::Clay)) return GetItemIcon(int32(ESurvivalItem::Stone));
    if(const auto* Cached=ItemIcons.Find(ItemID)) return Cached->Get();
    const FString Path=FString::Printf(TEXT("/Game/SurvivalArt/Textures/T_Icon_%d.T_Icon_%d"),ItemID,ItemID);
    auto* Texture=LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_NoWarn);
    ItemIcons.Add(ItemID,Texture);
    return Texture;
}

/** Draws an item's original icon, label and quantity, with a color fallback if missing. */
void ASurvivalHUD::DrawSlot(const ASurvivalCharacter& Character,int32 Index,float X,float Y,float W,float H)
{
    const auto Stack=Character.Inventory->GetSlot(Index);
    const bool Selected=Character.GetSelectedSlot()==Index;
    const bool Marked=Character.GetMarkedSlot()==Index;
    const bool Over=Character.IsInventoryOpen() && OverCell(X,Y,W,H);
    const FLinearColor Border=Over?DzTree::Bone:Marked?FLinearColor(0.20f,0.85f,0.6f):Selected?FLinearColor(0.95f,0.72f,0.28f):FLinearColor(.115f,.135f,.122f);
    DrawRect(Border,X,Y,W-4.f,H-4.f);
    DrawRect(Over?FLinearColor(.058f,.12f,.119f):Selected?FLinearColor(.094f,.074f,.043f):FLinearColor(.011f,.023f,.026f,.97f),X+2,Y+2,W-8,H-8);
    if(Selected || Marked || Over)Stamp(23,X+W*.5f-2,Y+4,20,Border);
    if(H>=80 && Stack.Count>0){
        const float RingSize=FMath::Min(W*.78f,H*.61f);
        Stamp(Selected || Over?27:24,X+W*.5f,Y+H*.37f,RingSize,DzTree::Bone);
    }
    LedgerText(FString::FromInt(Index+1),FLinearColor(0.58f,0.68f,0.68f),X+7.f,Y+5.f,nullptr,0.85f);
    if(Stack.Count<=0) { Stamp(23,X+W*.5f,Y+H*.5f,28,DzTree::Wire); return; }
    const ESurvivalItem Type=static_cast<ESurvivalItem>(SurvivalInventory::BasePiece(Stack.Type));
    FLinearColor Color(0.62f,0.60f,0.55f);
    switch(Type) {
        case ESurvivalItem::Food: Color=FLinearColor(0.85f,0.28f,0.32f); break;
        case ESurvivalItem::Water: Color=FLinearColor(0.18f,0.55f,0.9f); break;
        case ESurvivalItem::Wood: Color=FLinearColor(0.65f,0.38f,0.18f); break;
        case ESurvivalItem::Bark: Color=FLinearColor(.45f,.26f,.13f); break;
        case ESurvivalItem::Branch: Color=FLinearColor(.38f,.58f,.25f); break;
        default: break;
    }
    const FLinearColor Hue=Type==ESurvivalItem::Clay?FLinearColor(1.25f,.37f,.14f):
        Type==ESurvivalItem::Gold?FLinearColor(2.f,1.9f,.22f):FLinearColor::White;
    if(H>=80.f) {
        const float Size=FMath::Min3(56.f,W*.57f,H*.48f);
        const FString Label=USurvivalInventoryComponent::PieceName(Stack.Type);
        const float FontScale=FMath::Min(.98f,(W-16.f)/(Label.Len()*7.f+1));
        if(auto* Icon=GetItemIcon(static_cast<int32>(Type)))
            DrawTexture(Icon,X+(W-Size)*.5f,Y+H*.37f-Size*.5f,Size,Size,0,0,1,1,Hue);
        else LedgerBox(Color,X+W*.42f,Y+H*.28f,W*.16f,H*.22f);
        LedgerText(Label,FLinearColor::White,X+7,Y+H*.68f,nullptr,FontScale);
        LedgerText(FString::Printf(TEXT("x%d"),Stack.Count),FLinearColor(.99f,.8f,.45f),X+W-34,Y+5,nullptr,.94f);
        return;
    }
    const float IconSize=FMath::Min3(28.f,W*.32f,H*.47f);
    float LabelX=X+22.f;
    if(auto* Icon=GetItemIcon(static_cast<int32>(Type))) {
        DrawTexture(Icon,X+6.f,Y+H*.40f,IconSize,IconSize,0,0,1,1,Hue);
        LabelX=X+IconSize+9.f;
    } else LedgerBox(Color,X+9.f,Y+H*0.38f,8.f,H*0.35f);
    const FString Name=USurvivalInventoryComponent::PieceName(Stack.Type);
    const float LabelWidth=FMath::Max(10.f,X+W-8.f-LabelX);
    const float NameScale=FMath::Min(.9f,LabelWidth/FMath::Max(1.f,Name.Len()*6.f));
    LedgerText(Name,FLinearColor::White,LabelX,Y+H*0.30f,nullptr,NameScale);
    LedgerText(FString::Printf(TEXT("x%d"),Stack.Count),FLinearColor(0.83f,0.88f,0.88f),LabelX,Y+H*0.62f,nullptr,0.80f);
}

/** Render four backpack slots and four equipped items in keyboard order. */
void ASurvivalHUD::DrawQuickBar(const ASurvivalCharacter& Character)
{
    const float S=FMath::Min(1.2f,FMath::Min(Canvas->SizeX/950.f,Canvas->SizeY/860.f));
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY-54*S;
    const int32 Active=Character.ActiveGearSlot();
    float MX=-1,MY=-1;
    const bool Pointing=(Character.BeltPointer || Character.IsInventoryOpen()) && Character.PointerXY(MX,MY);
    const int Hover=Pointing?DzFieldUI::Mouse{MX,MY,float(Canvas->SizeX),float(Canvas->SizeY)}.Belt():0;
    const bool Drag=Pointing && Character.DragFrom>=0;
    const auto Source=Character.Inventory->GetSlot(Drag?Character.DragFrom:0);
    FString Hint;
    DrawRect(FLinearColor(.006f,.013f,.016f,.93f),X-436*S,Y-39*S,872*S,77*S);
    for(int Side:{-1,1}){
        DrawLine(X-436*S,Y+Side*39*S,X+436*S,Y+Side*39*S,DzTree::Gold,S);
        Stamp(23,X+Side*436*S,Y,38*S,DzTree::Gold);
    }
    Stamp(20,X,Y,42*S,DzTree::Gold);
    const TCHAR* Names[]={TEXT("Topór"),TEXT("Kilof"),TEXT("Broń I"),TEXT("Broń II")};
    for(int Key=1;Key<=8;++Key){
        const bool Pack=Key<=4;
        const int Gear=Pack?-1:int(SurvivalEquipment::QuickGear(Key));
        const auto Stack=Character.Inventory->GetSlot(Pack?Key-1:0);
        const auto Type=Pack?static_cast<ESurvivalItem>(SurvivalInventory::BasePiece(Stack.Type)):Character.Inventory->GetWorn(Gear);
        const bool Chosen=Pack?(Active<0 && Character.GetSelectedSlot()==Key-1):Gear==Active;
        const float A=X+DzFieldUI::SlotCenter(Key)*S;
        const bool Over=Hover==Key;
        const auto Glow=Drag && !DzFieldUI::Accept(Key,Source)?DzTree::Rust:DzTree::Patina;
        const auto Tint=Over?Glow:Chosen?DzTree::Gold:DzTree::Dim;
        if(Over){
            Stamp(28,A,Y-6*S,119*S,Glow);
            Stamp(29,A,Y-6*S,84*S,Glow);
        }
        if(Chosen)Stamp(28,A,Y-6*S,108*S,DzTree::Gold);
        Stamp(Chosen?27:24,A,Y-6*S,61*S,DzTree::Bone);
        if(auto* Tex=GetItemIcon(int(Type))){
            DrawTexture(Tex,A-19*S,Y-25*S,38*S,38*S,0,0,1,1,FLinearColor::White);
        }else Stamp(Pack?23:Key==5?1:Key==6?4:10,A,Y-6*S,36*S,DzTree::Wire);
        LedgerText(FString::FromInt(Key),Tint,A-43*S,Y-32*S,nullptr,1.05f*S);
        if(Pack && Stack.Count>0)LedgerText(FString::Printf(TEXT("x%d"),Stack.Count),DzTree::Bone,A+22*S,Y+2*S,nullptr,.79f*S);
        const FString Name=Type!=ESurvivalItem::None?USurvivalInventoryComponent::PieceName(Pack?Stack.Type:Character.Inventory->WornId(Gear)):Pack?FString(TEXT("Puste")):FString(Names[Key-5]);
        if(LoadSkillAtlas()){
            DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,A,Y,S};
            B.Text(Name,0,17,14,Chosen?DzTree::Gold:DzTree::Bone,0,1,96);
        }else LedgerText(Name,Tint,A-35*S,Y+17*S,nullptr,.8f*S);
        if(Chosen)Stamp(23,A,Y-38*S,26*S,DzTree::Gold);
        if(Over){
            Hint=Name+TEXT("   •   ");
            if(Drag){
                Hint=USurvivalInventoryComponent::PieceName(Source.Type)+TEXT("   •   ");
                Hint+=!DzFieldUI::Accept(Key,Source)?TEXT("Nie pasuje do tego pola"):
                    !Pack?TEXT("Upuść, aby wyposażyć"):Key==Character.DragFrom+1?TEXT("Pole źródłowe"):
                    !Stack.Count?TEXT("Upuść, aby przenieść"):Stack.Type==Source.Type?TEXT("Połącz stosy"):TEXT("Zamień stosy");
            }else Hint+=Type==ESurvivalItem::None?TEXT("Przeciągnij tu przedmiot z plecaka"):
                Pack?TEXT("Kliknij, aby wybrać. F używa przedmiotu."):TEXT("Kliknij, aby dobyć");
        }
    }
    if(Drag){
        if(auto* Image=GetItemIcon(int(Source.Type)))
            DrawTexture(Image,MX+10*S,MY-33*S,40*S,40*S,0,0,1,1,FLinearColor::White);
        if(!Hover)Hint=TEXT("Upuść na pasek   •   PPM anuluje");
    }
    if(!Hint.IsEmpty() && LoadSkillAtlas()){
        // Keep the pack notice and tooltip on separate rows even at 720p.
        const float CX=Character.IsInventoryOpen()?Canvas->SizeX*.5f:FMath::Clamp(MX,234*S,Canvas->SizeX-234*S);
        DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,CX,Y-106*S,S};
        B.Bar(-230,0,460,43,DzTree::Shadow);
        B.Bar(-230,0,460,2,DzTree::Gold);
        B.Text(Hint,0,10,17,DzTree::Bone,0,1,440);
    }
}

/** Resolves a clothing row with exactly the same geometry used to draw it. */
int32 ASurvivalHUD::EquipmentSlotAt(float X,float Y) const
{
    if(!bGridVisible || EquipH<=0 || X<EquipX || X>=EquipX+EquipW || Y<EquipY) return -1;
    const int32 Row=FMath::FloorToInt((Y-EquipY)/EquipH);
    const auto Slot=SurvivalEquipment::SlotAtRow(Row);
    return Slot==SurvivalEquipment::Slot::Count?-1:static_cast<int32>(Slot);
}

/** Resolves a recipe row; no hidden or out-of-range action can be clicked. */
int32 ASurvivalHUD::RecipeAt(float X,float Y) const
{
    if(!bGridVisible || CraftH<=0 || X<CraftX || X>=CraftX+CraftW || Y<CraftY) return -1;
    const int32 Recipe=FMath::FloorToInt((Y-CraftY)/CraftH);
    return SurvivalEquipment::RecipeAtRow(CraftPage,Recipe);
}

/** The header control is separate from all recipe click rows. */
bool ASurvivalHUD::ChangeRecipePageAt(float X,float Y)
{
    if(!bGridVisible || X<CraftX || X>=CraftX+CraftW || Y<CraftY-28.f || Y>=CraftY-4.f) return false;
    const int32 Pages=SurvivalEquipment::RecipePages;
    CraftPage=(CraftPage+(X<CraftX+CraftW*.5f?Pages-1:1))%Pages;
    return true;
}

/** Hit-tests the picture so clicking rotates the model instead of selecting a slot. */
bool ASurvivalHUD::IsPreviewAt(float X,float Y) const
{
    return (bGridVisible || StyleH>0) && X>=PreviewX && X<PreviewX+PreviewW && Y>=PreviewY && Y<PreviewY+PreviewH;
}

/** Renders backpack, actual preview texture, five equipment slots and eight recipe rows. */
void ASurvivalHUD::DrawInventory(const ASurvivalCharacter& Character)
{
    const float W=FMath::Min(1200.f,Canvas->SizeX*.96f);
    const float H=FMath::Min(650.f,Canvas->SizeY*.78f);
    if(W<560.f || H<360.f) {
        LedgerText(TEXT("Enlarge viewport to open backpack"),FLinearColor::White,20,180);
        return;
    }
    const float X=(Canvas->SizeX-W)*.5f,Y=FMath::Min((Canvas->SizeY-H)*.5f,Canvas->SizeY-H-143.f*FMath::Min(1.2f,Canvas->SizeY/860.f));
    const float Pad=14.f,Gap=10.f,LeftW=(W-2*Pad-2*Gap)*.40f,MiddleW=(W-2*Pad-2*Gap)*.24f;
    const float RightW=W-2*Pad-2*Gap-LeftW-MiddleW;
    const float Left=X+Pad,Mid=Left+LeftW+Gap,Right=Mid+MiddleW+Gap;
    const float Scale=FMath::Min3(1.f,W/1000.f,H/540.f);
    auto* Inv=Character.Inventory.Get();
    if(!Inv) return;
    DrawRect(FLinearColor(.002f,.006f,.009f,.72f),0,0,Canvas->SizeX,Canvas->SizeY);
    LedgerBox(FLinearColor(.026f,.019f,.015f,.985f),X,Y,W,H);
    for(float Edge:{Mid-5,Right-5}){
        DrawLine(Edge,Y+43,Edge,Y+H-24,DzTree::Wire,1);
        Stamp(23,Edge,Y+27,28,DzTree::Gold);
    }
    Stamp(0,Left+15,Y+24,40,DzTree::Gold);
    Stamp(9,Mid+15,Y+24,40,DzTree::Gold);
    Stamp(6,Right+15,Y+24,40,DzTree::Gold);
    LedgerBox(FLinearColor(.66f,.43f,.16f),X,Y,W,3.f);
    LedgerText(TEXT("Plecak"),DzTree::Gold,Left+36,Y+10.f,nullptr,1.38f*Scale);
    const float Mass=Inv->GetWeight()/1000.f;
    LedgerText(FString::Printf(TEXT("%d/12 miejsc | %.2f / 30 kg"),Inv->GetUsedSlots(),Mass),FLinearColor(.81f,.87f,.85f),Left,Y+43.f,nullptr,Scale);
    LedgerBox(FLinearColor(.13f,.19f,.20f),Left,Y+64.f,LeftW,6.f);
    LedgerBox(Mass>=27.f?FLinearColor(.94f,.35f,.13f):FLinearColor(.21f,.65f,.42f),Left,Y+64.f,LeftW*FMath::Clamp(Mass/30.f,0.f,1.f),6.f);
    GridX=Left; GridY=Y+81.f; CellW=LeftW/4.f; CellH=(H-190.f)/3.f;
    bGridVisible=true;
    for(int32 I=0;I<SurvivalInventory::Slots;++I) DrawSlot(Character,I,GridX+(I%4)*CellW,GridY+(I/4)*CellH,CellW,CellH);
    const float Footer=GridY+3.f*CellH+6.f;
    LedgerBox(OverCell(GridX+LeftW-105,GridY-71,105,26)?FLinearColor(.052f,.201f,.148f):FLinearColor(.21f,.14f,.065f),GridX+LeftW-105,GridY-71,105,26);
    LedgerText(TEXT("Scal stosy"),FLinearColor(.99f,.85f,.54f),GridX+LeftW-98,GridY-66,nullptr,.92f);
    const auto Current=Inv->GetSlot(Character.GetSelectedSlot());
    if(Current.Count>0) {
        LedgerText(FString::Printf(TEXT("%s  x%d   |   %.2f kg   |   Razem %d"),*USurvivalInventoryComponent::PieceName(Current.Type),
            Current.Count,SurvivalInventory::UnitGrams(Current.Type)*Current.Count/1000.f,Inv->RawCount(Current.Type)),
            FLinearColor(1.f,.82f,.48f),Left,Footer,nullptr,Scale);
    }
    FString ActionText=TEXT("PPM / F  Użyj lub załóż");
    if(Current.Type==SurvivalInventory::Item::Food || Current.Type==SurvivalInventory::Item::Water) {
        const auto Stats=Character.Vitals->GetVitals();
        const float Gain=SurvivalInventory::ServingGain(Current.Type,Stats.Hunger,Stats.Thirst);
        const bool Eating=Current.Type==SurvivalInventory::Item::Food;
        ActionText=Gain>0.f?FString::Printf(TEXT("PPM / F  %s +%.1f"),Eating?TEXT("Zjedz"):TEXT("Wypij"),Gain):
            (Eating?TEXT("Pełny żołądek"):TEXT("Brak pragnienia"));
    }
    LedgerText(ActionText+TEXT("     M  Przenieś     N  Podziel"),FLinearColor::White,Left,Footer+21.f,nullptr,.96f*Scale);
    LedgerText(TEXT("G  Wyrzuć    H  Stos    Tab  Zamknij    LPM  Przeciągnij"),FLinearColor(.8f,.78f,.7f),Left,Footer+40.f,nullptr,.92f*Scale);

    LedgerText(TEXT("Postać"),DzTree::Gold,Mid+36,Y+10.f,nullptr,1.38f*Scale);
    PreviewX=Mid; PreviewY=Y+43.f; PreviewW=MiddleW; PreviewH=FMath::Min(H*.31f,MiddleW*1.25f);
    LedgerBox(FLinearColor(.04f,.07f,.075f),PreviewX,PreviewY,PreviewW,PreviewH);
    if(auto* Texture=Character.GetPreviewTexture()) {
        // Fit the 320:400 camera image without changing its aspect ratio.
        const float TW=FMath::Min(PreviewW,PreviewH*.8f),TH=TW*1.25f;
        DrawTexture(Texture,PreviewX+(PreviewW-TW)*.5f,PreviewY+(PreviewH-TH)*.5f,TW,TH,0,0,1,1,FLinearColor::White);
    } else LedgerText(TEXT("Brak podglądu"),FLinearColor(.7f,.76f,.75f),PreviewX+8.f,PreviewY+10.f,nullptr,.85f*Scale);
    LedgerText(TEXT("V Obrót    P Kreator postaci"),FLinearColor(.72f,.81f,.78f),Mid,PreviewY+PreviewH+3.f,nullptr,.82f*Scale);
    const float WornY=PreviewY+PreviewH+23.f;
    LedgerText(FString::Printf(TEXT("EKWIPUNEK  • %.1f kg  • %d%%"),Inv->GetWornWeight()/1000.f,Inv->ArmourGuard()),FLinearColor::White,Mid,WornY,nullptr,.92f*Scale);
    EquipX=Mid; EquipY=WornY+20.f; EquipW=MiddleW;
    EquipH=(Y+H-48.f-EquipY)/SurvivalEquipment::Slots;
    const auto Selected=Inv->GetSlot(Character.GetSelectedSlot());
    for(int32 I=0;I<SurvivalEquipment::Slots;++I) {
        const auto Slot=SurvivalEquipment::SlotAtRow(I);
        const int32 SlotID=static_cast<int32>(Slot);
        const auto Type=Inv->GetWorn(SlotID); const float Row=EquipY+I*EquipH;
        const bool Compatible=Selected.Count>0 && SurvivalEquipment::CanEquipInSlot(Selected.Type,Slot);
        DrawRect(Compatible?FLinearColor(.15f,.34f,.23f):FLinearColor(.032f,.054f,.053f),EquipX,Row,EquipW,EquipH-2.f);
        if(OverCell(EquipX,Row,EquipW,EquipH))DrawRect(DzTree::Gold,EquipX,Row,3,EquipH-2);
        if(Type!=ESurvivalItem::None)Stamp(23,EquipX+EquipW-12,Row+EquipH*.5f,21,DzTree::Gold);
        LedgerText(USurvivalInventoryComponent::EquipmentSlotName(SlotID)+TEXT(": ")+USurvivalInventoryComponent::PieceName(Inv->WornId(SlotID)),
            Type==ESurvivalItem::None?FLinearColor(.60f,.68f,.68f):FLinearColor(.87f,.94f,.84f),EquipX+6.f,Row+1.f,nullptr,.84f*Scale);
    }

    LedgerText(TEXT("Rzemiosło"),DzTree::Gold,Right+36,Y+10.f,nullptr,1.38f*Scale);
    CraftX=Right; CraftY=Y+69.f; CraftW=RightW; CraftH=(H-146.f)/SurvivalEquipment::RecipesPerPage;
    DrawRecipes(Character,Scale);
    LedgerText(TEXT("LPM  Wytwórz    Shift + LPM  Do 5    Ctrl + LPM  Przypnij"),FLinearColor(.99f,.83f,.55f),Right,Y+H-66,nullptr,.88f*Scale);
    if(Character.DragFrom<0 && !OverCell(0,Canvas->SizeY-115,Canvas->SizeX,115))LedgerText(Inv->GetNotice(),FLinearColor(.95f,.78f,.38f),Left,Y+H-34.f,nullptr,.95f*Scale);
}

/** Match the exact button rectangle used by the inventory renderer. */
bool ASurvivalHUD::MergeAt(float X,float Y) const
{
    const float End=GridX+CellW*4;
    return bGridVisible && X>=End-105 && X<End && Y>=GridY-71 && Y<GridY-45;
}

/** Toggle a valid recipe without altering ingredient counts or knowledge. */
void ASurvivalHUD::ToggleTracked(int32 Recipe)
{
    if(Recipe>=0 && Recipe<SurvivalEquipment::Recipes) Tracked=Tracked==Recipe?-1:Recipe;
}

/** Show owned quantities first, including items spread across multiple stacks. */
FString ASurvivalHUD::Ingredients(const ASurvivalCharacter& Character,int32 Recipe) const
{
    FString Text;
    const auto Data=SurvivalEquipment::Definition(Recipe);
    for(const auto& Part:Data.Cost) if(Part.Count>0) {
        const auto Type=static_cast<ESurvivalItem>(Part.Type);
        if(!Text.IsEmpty()) Text+=TEXT("   ");
        Text+=FString::Printf(TEXT("%s %d/%d"),*USurvivalInventoryComponent::ItemName(Type),Character.Inventory->CountItem(Type),Part.Count);
    }
    return Text;
}

/** Keep the pinned shopping list visible while the backpack is closed. */
void ASurvivalHUD::DrawTracker(const ASurvivalCharacter& Character)
{
    if(Tracked<0 || Character.IsJournalOpen() || Canvas->SizeY<440) return;
    const auto Type=static_cast<ESurvivalItem>(SurvivalEquipment::Definition(Tracked).Output);
    const float W=FMath::Min(390.f,Canvas->SizeX*.45f);
    const auto* Inv=Character.Inventory.Get();
    const TCHAR* State=Inv->CanCraft(Tracked)?TEXT("GOTOWE"):!Inv->GetStory().AllowsRecipe(Tracked)?TEXT("ZABLOKOWANE"):
        Inv->HasIngredients(Tracked)?TEXT("BRAK MIEJSCA"):TEXT("ZBIERAJ");
    LedgerBox(FLinearColor(.034f,.023f,.015f,.92f),22,195,W,59);
    LedgerText(FString::Printf(TEXT("%s    %s"),State,*USurvivalInventoryComponent::ItemName(Type)),FLinearColor(1,.8f,.42f),31,202);
    const FString Cost=Ingredients(Character,Tracked);
    LedgerText(Cost,FLinearColor::White,31,226,nullptr,FMath::Min(.97f,(W-20)/(Cost.Len()*7.f+1)));
}

/** Recipe state and costs share the same source as the click transaction. */
void ASurvivalHUD::DrawRecipes(const ASurvivalCharacter& Character,float Scale)
{
    const auto* Inv=Character.Inventory.Get();
    const FLinearColor Gold(.98f,.78f,.42f),Mint(.53f,.94f,.66f),Muted(.8f,.76f,.69f);
    LedgerBox(FLinearColor(.16f,.105f,.052f),CraftX,CraftY-28,CraftW,24);
    LedgerText(FString::Printf(TEXT("<  Wstecz       %d / %d"),CraftPage+1,SurvivalEquipment::RecipePages),Gold,CraftX+9,CraftY-24,nullptr,Scale);
    LedgerText(TEXT("Dalej  >"),Gold,CraftX+CraftW-65*Scale,CraftY-24,nullptr,Scale);
    for(int32 I=0;I<SurvivalEquipment::PageRows(CraftPage);++I) {
        const int32 ID=SurvivalEquipment::RecipeAtRow(CraftPage,I);
        const auto Type=static_cast<ESurvivalItem>(SurvivalEquipment::Definition(ID).Output);
        const bool Known=Inv->GetStory().AllowsRecipe(ID);
        const bool Learn=Inv->GetStory().CanLearnRecipe(ID);
        const int32 Limit=Inv->CraftLimit(ID);
        const float Row=CraftY+I*CraftH,Icon=FMath::Min(38.f,CraftH-10),TX=CraftX+Icon+13;
        LedgerBox(Limit?FLinearColor(.048f,.15f,.085f):FLinearColor(.065f,.05f,.037f),CraftX,Row,CraftW,CraftH-3);
        if(ID==Tracked || OverCell(CraftX,Row,CraftW,CraftH)) DrawRect(ID==Tracked?Gold:DzTree::Patina,CraftX,Row,4,CraftH-3);
        if(auto* Image=GetItemIcon(static_cast<int32>(Type))) DrawTexture(Image,CraftX+7,Row+4,Icon,Icon,0,0,1,1,FLinearColor::White);
        const FString Action=Limit?FString::Printf(TEXT("Max %d"),Limit):!Known?(Learn?TEXT("PPM Nauka"):TEXT("Zadanie")):
            Inv->HasIngredients(ID)?TEXT("Brak miejsc"):TEXT("Braki");
        const FString Title=USurvivalInventoryComponent::ItemName(Type);
        LedgerText(Title,FLinearColor::White,TX,Row+3,nullptr,FMath::Min(Scale,(CraftW-Icon-22-75*Scale)/(Title.Len()*7.f+1)));
        LedgerText(Action,Limit?Mint:Gold,CraftX+CraftW-74*Scale,Row+3,nullptr,.91f*Scale);
        const FString Detail=Known || Learn?Ingredients(Character,ID):FString(TEXT("Nauka • "))+UTF8_TO_TCHAR(SurvivalStory::SkillName(SurvivalStory::RequiredForRecipe(ID)));
        LedgerText(Detail,Muted,TX,Row+CraftH*.49f,nullptr,FMath::Min(.95f*Scale,(CraftW-Icon-22)/(Detail.Len()*7.f+1)));
    }
}

/** The row bounds exactly match the canvas layout. */
int32 ASurvivalHUD::StyleAt(float X,float Y,int32 Field,int32& Choice) const
{
    namespace A=SurvivalAvatar;
    Choice=-1;
    if(StyleH<=0 || Field<0 || Field>=A::Count)return -1;
    const float S=StyleH/65.f;
    const float U=(X-StyleX)/S,V=(Y-StyleY)/S;
    if(V>=492 && V<530 && U>=-464 && U< -24)
        return A::Count+(U< -380?12:U< -316?13:U< -232?14:U< -143?6:5);
    if(U<0 || U>=496)return -1;

    if(V>=-106 && V< -68){
        if(U<164)return A::Count+10;
        if(U>=169 && U<347)return A::Count+11;
    }
    if(V>=-54 && V< -10)return A::Order[A::Starts[int32(U*A::Pages/496.f)]];
    if(A::Page(Field)==4 && V>=342 && V<384 && U<495)return A::Count+7+int32(U/165);
    if(V>=404 && V<446)return A::Count+(U<88?0:U<174?1:U<302?15:U<398?2:3);
    if(V>=458 && V<502)return A::Count+4;
    const int32 Page=A::Page(Field);
    const float RowHeight=A::RowHeight(Page);
    if(V<0 || V>=RowHeight*(A::Starts[Page+1]-A::Starts[Page]))return -1;
    const int32 I=A::Order[A::Starts[Page]+int32(V/RowHeight)];
    if(U>=192 && U<232)Choice=-2;
    if(U>=456)Choice=-3;
    if(U>=232 && U<456){
        if(A::PaletteIndex(I)>=0 || A::Slider(I))Choice=int32((U-232)*A::Options[I]/224);
        else Choice=-3;
    }
    return I;
}

void ASurvivalHUD::DrawStyle(const ASurvivalCharacter& Character)
{
    namespace A=SurvivalAvatar;
    const float S=FMath::Min3(1.6f,Canvas->SizeX/1032.f,Canvas->SizeY/700.f);
    const float X=(Canvas->SizeX-1000*S)*.5f,Y=(Canvas->SizeY-670*S)*.5f;
    const FLinearColor Gold(.96f,.71f,.36f),Paper(.92f,.9f,.79f),Muted(.54f,.65f,.61f);
    const FLinearColor Dark(.012f,.026f,.03f),Panel(.028f,.055f,.059f),Active(.046f,.178f,.154f);
    const auto Box=[&](float L,float T,float W,float H,FLinearColor Color){
        DrawRect(Color,X+L*S,Y+T*S,W*S,H*S);
    };
    const auto Print=[&](float L,float T,const FString& Caption,FLinearColor Color,float Size=1.f){
        LedgerText(Caption,Color,X+L*S,Y+T*S,nullptr,Size*S);
    };
    const auto Button=[&](float L,float T,float W,float H,const FString& Caption,bool Selected=false,bool Enabled=true){
        const bool Over=Enabled && OverCell(X+L*S,Y+T*S,W*S,H*S);
        Box(L,T,W,H,Over?FLinearColor(.09f,.24f,.20f):Selected?Active:Panel);
        if(Selected)Box(L,T+H-2,W,2,Gold);
        Print(L+(W<70?6:13),T+(H-18)*.5f,Caption,!Enabled?Muted:Selected?Gold:Paper,1.02f);
    };
    const auto& Profile=Character.AvatarStyle();
    const int32 Current=Character.AvatarRow(),Page=A::Page(Current);
    DrawRect(FLinearColor(.006f,.012f,.014f,Character.IsCreatingPlayer()?1.f:.89f),0,0,Canvas->SizeX,Canvas->SizeY);
    Box(0,0,1000,670,Dark);Box(0,0,1000,2,Gold);
    Print(20,18,TEXT("Kreator postaci"),Gold,1.55f);
    Print(321,23,FString::Printf(TEXT("%d cm"),Character.PreviewStyle().Cm()),Paper,1.1f);
    Button(484,10,164,38,Character.ComparingStyle()?TEXT("Po zmianach"):TEXT("Porównaj"),Character.ComparingStyle());
    Button(653,10,178,38,TEXT("Resetuj cechę"));
    PreviewX=X+20*S; PreviewY=Y+56*S; PreviewW=440*S; PreviewH=550*S;
    if(auto* Image=Character.GetPreviewTexture())
        DrawTexture(Image,PreviewX,PreviewY,PreviewW,PreviewH,0,0,1,1,FLinearColor::White);
    if(Character.ComparingStyle())Print(34,68,TEXT("Przed zmianami"),Gold);
    Button(20,608,81,38,TEXT("Przód"));
    Button(104,608,61,38,TEXT("3/4"));
    Button(168,608,81,38,TEXT("Profil"));
    Button(252,608,86,38,TEXT("V  Obrót"));
    Button(341,608,119,38,Character.FaceView()?TEXT("Z  Sylwetka"):TEXT("Z  Twarz"));
    StyleX=X+484*S;StyleY=Y+116*S;StyleW=496*S;StyleH=65*S;
    static const TCHAR* const Tabs[]={TEXT("Ciało"),TEXT("Budowa"),TEXT("Twarz"),TEXT("Styl"),TEXT("Rysy"),TEXT("Detale"),TEXT("Kształt")};
    static_assert(UE_ARRAY_COUNT(Tabs)==A::Pages);
    for(int32 J=0;J<A::Pages;++J)Button(484+496.f*J/A::Pages,62,496.f/A::Pages-3,44,Tabs[J],Page==J);
    static const TCHAR* const Names[]={TEXT("Sylwetka"),TEXT("Wzrost"),TEXT("Budowa ciała"),TEXT("Barki"),
        TEXT("Talia"),TEXT("Szczęka"),TEXT("Szerokość twarzy"),TEXT("Nos"),TEXT("Skóra"),TEXT("Oczy"),
        TEXT("Fryzura"),TEXT("Kolor włosów"),TEXT("Zarost"),TEXT("Tunika"),TEXT("Skóra odzieży"),
        TEXT("Nogi / tułów"),TEXT("Klatka piersiowa"),TEXT("Biust"),TEXT("Kości policzkowe"),TEXT("Uda"),TEXT("Łydki"),
        TEXT("Szerokość szyi"),TEXT("Przedramiona"),TEXT("Rozstaw oczu"),TEXT("Otwarcie oczu"),
        TEXT("Wysokość brwi"),TEXT("Szerokość ust"),TEXT("Wysunięcie brody"),TEXT("Szerokość nosa"),
        TEXT("Pełność ust"),TEXT("Łuk brwi"),TEXT("Piegi"),TEXT("Rumieniec"),TEXT("Cień pod oczami"),TEXT("Owal twarzy"),
        TEXT("Nachylenie oczu"),TEXT("Czubek nosa"),TEXT("Kąciki ust"),TEXT("Długość brody"),TEXT("Rasa")};
    static_assert(UE_ARRAY_COUNT(Names)==A::Count);
    for(int32 J=A::Starts[Page];J<A::Starts[Page+1];++J){
        const int32 I=A::Order[J],N=Profile.Value[I],Count=A::Options[I],Palette=A::PaletteIndex(I);
        const float RowHeight=A::RowHeight(Page);
        const float Top=116+(J-A::Starts[Page])*RowHeight;
        const bool Hover=OverCell(StyleX,Y+Top*S,StyleW,RowHeight*S);
        Box(484,Top,496,RowHeight-4,I==Current?Active:Hover?FLinearColor(.055f,.11f,.106f):Panel);
        if(I==Current)Box(484,Top,3,RowHeight-4,Gold);
        if(I==A::Race){
            static const TCHAR* const Races[]={TEXT("Człowiek"),TEXT("Ork"),TEXT("Elf"),TEXT("Gnom")};
            static const TCHAR* const Passive[]={TEXT("+15% regeneracji energii"),TEXT("−12% obrażeń bezpośrednich"),
                TEXT("+8% szybkości sprintu"),TEXT("+25% szybkości w kucki")};
            static const TCHAR* const Power[]={TEXT("+25 zdrowia"),TEXT("−50% obrażeń przez 8 s"),
                TEXT("+30% chodu i sprintu na 8 s"),TEXT("+60 energii, sprint za darmo 8 s")};
            static_assert(UE_ARRAY_COUNT(Races)==A::Options[A::Race] && UE_ARRAY_COUNT(Passive)==A::Options[A::Race] &&
                UE_ARRAY_COUNT(Power)==A::Options[A::Race]);
            Print(496,Top+4,FString::Printf(TEXT("Rasa   %s"),Races[N]),Gold,1.02f);
            Print(689,Top+4,TEXT("<"),Gold);
            Print(716,Top+4,Passive[N],Paper,.90f);
            Print(954,Top+4,TEXT(">"),Gold);
            Print(496,Top+28,FString::Printf(TEXT("T   %s   •   %s   /   45 s"),RaceSkill(Profile.Kind()),Power[N]),Paper,.92f);
            continue;
        }
        Print(498,Top+20,Names[I],Paper,1.04f);
        Print(689,Top+19,TEXT("<"),Gold,1.14f);
        Print(954,Top+19,TEXT(">"),Gold,1.14f);
        if(Palette>=0){
            for(int32 K=0;K<Count;++K){
                const unsigned C=A::SwatchColor(Profile,Palette,K);
                const float L=716+224.f*K/Count;
                if(K==N)Box(L+1,Top+12,35,37,Gold);
                Box(L+4,Top+15,29,31,FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)));
            }
        }else if(A::Slider(I)){
            Print(796,Top+7,I==A::Height?FString::Printf(TEXT("%d cm"),Profile.Cm()):I==A::Freckles?FString::Printf(TEXT("%d / 8"),N):FString::Printf(TEXT("%+d"),N-4),Gold);
            for(int32 K=0;K<Count;++K){
                const float W=224.f/Count;
                Box(716+K*W+1,Top+(K==N?30:35),W-3,K==N?18:8,K<=N?Gold:Muted*.4f);
            }
        }else{
            static const TCHAR* const Cuts[]={TEXT("Brak"),TEXT("Krótkie"),TEXT("Kok"),TEXT("Długie"),TEXT("Warkocze"),TEXT("Kucyk"),TEXT("Zaczes")};
            static const TCHAR* const Beards[]={TEXT("Brak"),TEXT("Pełna broda"),TEXT("Kilkudniowy"),TEXT("Wąsy"),TEXT("Kozia bródka")};
            static_assert(UE_ARRAY_COUNT(Cuts)==A::Options[A::Hair] && UE_ARRAY_COUNT(Beards)==A::Options[A::Beard]);
            const TCHAR* Value=I==A::Hair?Cuts[N]:I==A::Body?(N?TEXT("Mężczyzna"):TEXT("Kobieta")):Beards[N];
            Print(774,Top+20,Value,Gold,1.06f);
        }
    }
    if(Page==4){
        static const TCHAR* const Looks[]={TEXT("Delikatne"),TEXT("Wyraziste"),TEXT("Szerokie")};
        for(int32 J=0;J<3;++J){
            auto Candidate=Profile;
            A::facePreset(Candidate,J);
            Button(484+165*J,458,162,42,Looks[J],std::equal(Profile.Value,Profile.Value+A::Count,Candidate.Value));
        }
    }
    if(Page==3)Print(495,465,TEXT("Podgląd stroju bez pancerza i broni"),Muted);
    Button(484,520,85,42,TEXT("Cofnij"),false,Character.CanUndoStyle());
    Button(572,520,83,42,TEXT("Ponów"),false,Character.CanRedoStyle());
    Button(658,520,125,42,TEXT("Losuj kartę"));
    Button(786,520,93,42,TEXT("Losuj"));
    Button(882,520,95,42,TEXT("Przywróć"));
    Button(484,574,493,44,Character.IsCreatingPlayer()?TEXT("Enter    Rozpocznij grę"):TEXT("P    Zapisz wygląd"),true);
    Print(484,630,Character.IsCreatingPlayer()?TEXT("F6   Wczytaj grę       Home   Importuj"):TEXT("Tab   Anuluj zmiany"),Muted,.99f);
    Print(853,22,TEXT("Esc   Menu"),Muted);
    if(Character.Inventory && Character.Inventory->NoticeFresh() &&
       !Character.Inventory->GetNotice().StartsWith(TEXT("Find the mentor")))
        Print(20,649,Character.Inventory->GetNotice(),Gold,.8f);
}

/** Text stays readable against both the sky and a dark monster silhouette. */
void ASurvivalHUD::DrawDuelPoint(const FString& Label,FLinearColor Tint,float X,float Y,float Alpha)
{
    float W=0,H=0;
    GetTextSize(Label,W,H,nullptr,1.45f);
    const float Left=X-W*.5f;
    LedgerBox(FLinearColor(.012f,.008f,.006f,.8f*Alpha),Left-7,Y-3,W+14,H+6);
    Tint.A=Alpha;
    LedgerText(Label,Tint,Left,Y,nullptr,1.45f);
}

/** Show nearby patrol levels without stacking labels or revealing hidden targets. */
void ASurvivalHUD::DrawHuntLevels(const ASurvivalCharacter& Hero,bool Tour)
{
    if(!Hero.Wildlife || !Canvas)return;
    TArray<FVector2D> Shown;
    auto* PC=GetOwningPlayerController();
    if(!PC)return;
    for(int32 I=0;I<Hero.Wildlife->used*DzEco::Slots && Hero.WildActors.IsValidIndex(I);++I){
        auto* Mob=Hero.WildActors[I].Get();
        if(!Mob || Mob->Brain.Level<1 || Mob->Brain.Health<=0 || Hero.DuelTarget.Get()==Mob)continue;
        if(!Tour && (Hero.GetDistanceTo(Mob)>1700.f || !PC->LineOfSightTo(Mob)))continue;
        const FVector P=Project(Mob->GetActorLocation()+FVector(0,0,36+Mob->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
        if(P.Z<=0 || P.X<42 || P.X>Canvas->SizeX-42 || P.Y<(Tour?35:175) || P.Y>Canvas->SizeY-95)continue;
        bool Free=true;
        for(auto At:Shown)if(FMath::Abs(P.X-At.X)<78 && FMath::Abs(P.Y-At.Y)<28)Free=false;
        if(!Free)continue;
        Shown.Emplace(P.X,P.Y);
        LedgerBox(FLinearColor(.01f,.018f,.019f,.88f),P.X-35,P.Y-13,70,25);
        LedgerText(FString::Printf(TEXT("Poz. %d"),Mob->Brain.Level),FLinearColor(1.f,.82f,.42f),P.X-24,P.Y-8,nullptr,1.04f);
    }
}

/** Draw the target's actual scaled health and telegraph. */
void ASurvivalHUD::DrawDuel(const ASurvivalCharacter& Hero)
{
    // Clear the compass even when it shows a resource and a map pin together.
    const float Mid=Canvas->SizeX*.5f;
    const bool External=Hero.OutsideView();
    const float Top=External?15.f:(Hero.MapChoice.Pin>=0 && Hero.Survey!=0)?94.f:72.f;
    const float Width=FMath::Min(386.f,Canvas->SizeX*.68f);
    const float Left=External?Canvas->SizeX-Width-17.f:FMath::Min(Canvas->SizeX-Width-10.f,FMath::Max(Top>90?372.f:287.f,Mid-Width*.5f));
    const FLinearColor Gold(.98f,.7f,.32f),Paper(1.f,.92f,.74f),Dark(.018f,.012f,.009f,.93f);
    const FString State=Hero.DuelLabel();
    if(const auto* Target=Hero.DuelTarget.Get()){
        const auto& Brain=Target->Brain;
        const int32 Maximum=Brain.profile().HP;
        const float Fraction=FMath::Clamp(Brain.Health/Maximum,0.f,1.f);
        LedgerBox(Dark,Left,Top,Width,42);
        const FString HP=(Brain.Level>0?FString::Printf(TEXT("Poz. %d   "),Brain.Level):FString())+FString::Printf(TEXT("%s   %d / %d HP"),Target->EncounterName(),FMath::CeilToInt(Brain.Health),Maximum);
        // A single enemy can also telegraph a long directional attack.
        const bool Alert=State.StartsWith(TEXT("ATAK")) || (Hero.WildGroup.count<=1 && Brain.Telegraph);
        const auto Tone=Alert?FLinearColor(1.f,.29f,.08f):Gold;
        LedgerBox(Dark,Left,Top+42,Width,26);
        if(LoadSkillAtlas()){
            DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,Left,Top,1};
            B.Text(HP,10,3,16,Paper,0,0,Width-20);
            B.Text(State,10,44,15,Tone,0,0,Width-20);
        }else{
            LedgerText(HP,Paper,Left+10,Top+3);
            LedgerText(State,Tone,Left+10,Top+44,nullptr,.9f);
        }
        LedgerBox(FLinearColor(.14f,.035f,.023f),Left+10,Top+27,Width-20,8);
        LedgerBox(FLinearColor(.82f,.054f,.032f),Left+10,Top+27,(Width-20)*Fraction,8);
        LedgerBox(FLinearColor(1.f,.32f,.11f),Left+10,Top+27,(Width-20)*Fraction,2);
    }else if(!State.IsEmpty()){
        LedgerBox(Dark,Left,Top,Width,30);
        if(LoadSkillAtlas()){
            DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,Left,Top,1};
            B.Text(State,10,4,15,Gold,0,0,Width-20);
        }else LedgerText(State,Gold,Left+10,Top+4,nullptr,.9f);
    }
    // Separate the defenders' results from the player's own guard feedback.
    for(int32 I:Hero.WildGroup.ids)if(I>=DzEco::Population){
        const auto* Fighter=Hero.WildActors[I].Get();
        if(!Fighter || Fighter->Sentinel.flash<=0)continue;
        const auto& Info=Fighter->Sentinel;
        const TCHAR* Verb=Info.result==DzSentinel::Reply::Blade?TEXT("PARADA"):
            Info.result==DzSentinel::Reply::Shield?TEXT("BLOK"):TEXT("TRAFIENIE");
        const auto Label=FString::Printf(TEXT("%s   %s"),Fighter->EncounterName(),Verb);
        DrawDuelPoint(Label,Paper,Mid,Top+96+32*Info.rank,FMath::Min(1.f,Info.flash*8.f));
    }
    using Kind=DzCombat::Feedback::Kind;
    const double Now=GetWorld()->GetTimeSeconds();
    int32 DealtRow=0;
    for(const auto& Point:Hero.DuelFeedback.Recent){
        const float Alpha=Point.Opacity(Now);
        if(Alpha<=0) continue;
        const float Y=Canvas->SizeY*.49f-82.f*float(Now-Point.Start);
        const float Offset=Canvas->SizeX*(External?.255f:.13f);
        if(Point.Type==Kind::Dealt){
            DrawDuelPoint(FString::Printf(TEXT("−%d"),Point.Amount),Gold,Mid+Offset,Y-25.f*DealtRow++,Alpha);
        }else if(Point.Type==Kind::Taken){
            DrawDuelPoint(FString::Printf(TEXT("−%d HP"),Point.Amount),FLinearColor(1.f,.21f,.13f),Mid-Offset,Y+37,Alpha);
        }else{
            const TCHAR* Verb=Point.Type==Kind::Block?TEXT("BLOK"):TEXT("PARADA");
            DrawDuelPoint(FString::Printf(TEXT("%s %d"),Verb,Point.Amount),FLinearColor(.23f,.84f,1.f),Mid-Offset,Y,Alpha);
        }
    }
}

/** Validate the locally generated raw texture before exposing any UVs to the runtime. */
bool ASurvivalHUD::LoadSkillAtlas()
{
    if(SkillAtlasAttempted) return SkillAtlas!=nullptr;
    SkillAtlasAttempted=true;
    TArray<uint8> Raw;
    if(!FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("SkillArt.bgra"))) || Raw.Num()!=2048*2048*4) return false;
    FMemory::Memcpy(SkillWidths,Raw.GetData()+Raw.Num()-256,256);
    SkillAtlas=UTexture2D::CreateTransient(2048,2048,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(Raw.GetData(),Raw.Num()));
    if(!SkillAtlas)return false;
    SkillAtlas->NeverStream=true;
    SkillAtlas->SRGB=true;
    SkillAtlas->Filter=TF_Bilinear;
    SkillAtlas->UpdateResource();
    UE_LOG(LogTemp,Display,TEXT("SkillAtlas ready 2048"));
    return true;
}

/** Reuse the same cached glyph metrics for every screen. */
void ASurvivalHUD::LedgerText(const FString& Value,FLinearColor Tint,float X,float Y,UFont* Font,float Scale,bool Position)
{
    if(Value.Contains(TEXT("²")) || !LoadSkillAtlas() || Font || Position || Value.Contains(TEXT("\n"))){
        DrawText(Value,Tint,X,Y,Font,Scale,Position);
        return;
    }
    const bool Title=Scale>=1.19f;
    if(Tint.R>.95f && Tint.G>.95f && Tint.B>.95f) Tint=DzTree::Bone;
    DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,0,0,1};
    B.Text(Value,X,Y,Scale*(Title?17.f:15.f),Tint,Title?1:0,0,FMath::Max(1.f,Canvas->SizeX-X-3.f));
}

/** Themed panels use the unlettered forest portion of the skill illustration. */
void ASurvivalHUD::LedgerBox(FLinearColor Tint,float X,float Y,float W,float H)
{
    if(W<=0 || H<=0)return;
    const bool Dark=Tint.R<.10f && Tint.G<.11f && Tint.B<.11f && Tint.A>.7f && W>45 && H>12;
    if(!Dark){DrawRect(Tint,X,Y,W,H);return;}
    const bool Large=W>=320 && H>=145;
    DrawRect(FLinearColor(.009f,.018f,.021f,Tint.A),X,Y,W,H);
    if(Large && LoadSkillAtlas()){
        DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,0,0,1};
        B.Blit(48,140,1000,645,X,Y,W,H,FLinearColor(1,1,1,.43f));
    }
    const FLinearColor Rim(.46f,.31f,.14f,.78f);
    DrawRect(Rim,X,Y,W,1);
    DrawRect(Rim,X,Y+H-1,W,1);
    if(!Large)return;
    for(int Side:{-1,1}){
        const float A=Side>0?X:X+W;
        DrawLine(A,Y,A,Y+H,Rim,1);
        for(int End:{-1,1}){
            const float C=End>0?Y:Y+H;
            DrawLine(A,C+End*12,A+Side*12,C,DzTree::Gold,1.3f);
            DrawLine(A,C,A+Side*32,C,DzTree::Gold,2);
        }
    }
}

/** Draw the engraved icon at the requested centre. */
void ASurvivalHUD::Stamp(int32 ID,float X,float Y,float Size,FLinearColor Tint)
{
    if(!LoadSkillAtlas())return;
    DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,0,0,1};
    B.Icon(ID,X,Y,Size,Tint);
}

/** Match the input controller's pixel coordinates without mutating selection. */
bool ASurvivalHUD::OverCell(float X,float Y,float W,float H)
{
    float A=0,B=0;
    auto* PC=GetOwningPlayerController();
    return PC && PC->GetMousePosition(A,B) && A>=X && A<X+W && B>=Y && B<Y+H;
}

/** Compose from owner data only, leaving the replicated state untouched. */
bool ASurvivalHUD::DrawSkillAtlas(const ASurvivalCharacter& Player)
{
    if(!LoadSkillAtlas())return false;
    const float S=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    DrawRect(FLinearColor(.006f,.009f,.011f,.94f),0,0,Canvas->SizeX,Canvas->SizeY);
    DzTree::CanvasBrush B{*this,SkillAtlas.Get(),SkillWidths,(Canvas->SizeX-1600*S)*.5f,(Canvas->SizeY-900*S)*.5f,S};
    const DzTree::Page Page{Player.Inventory->HeroStats(),Player.Inventory->GetStory(),Player.HeroSelection,Player.AttributesOpen,Player.HeroPreview,{Player.TreeX,Player.TreeY},Player.TreeHover};
    DzTree::Render(B,Page);
    return true;
}

namespace DzHeroPanel {
/** Polish text is kept out of the platform-independent checkpoint model. */
struct Entry {const TCHAR* Name; const TCHAR* Talent; const TCHAR* Gain; const TCHAR* Effect;};
static const Entry Rows[]={
    {TEXT("Drwalstwo"),TEXT("Kora i popiół"),TEXT("Odbierz drewno z powalonego drzewa.  +2 PD za kłodę"),TEXT("Głód narasta wolniej")},
    {TEXT("Górnictwo"),TEXT("Chłód żyły"),TEXT("Odbierz urobek ze skały lub złoża.  +5 PD"),TEXT("Wolniej tracisz wodę")},
    {TEXT("Rzemiosło"),TEXT("Oszczędny ruch"),TEXT("Wykonaj przedmiot z receptury.  +2 PD za wykonanie"),TEXT("Sprint zużywa mniej wytrzymałości")},
    {TEXT("Walka"),TEXT("Oddech ocalałego"),TEXT("Pokonaj wroga poza areną.  +10 PD"),TEXT("Szybciej odzyskujesz wytrzymałość")}
};
static_assert(UE_ARRAY_COUNT(Rows)==DzHero::Count,"Missing discipline description");

/** Explain exactly why a selected talent cannot be purchased. */
static FString Hint(const DzHero::Progress& P,int I,const SurvivalStory::Model& Story)
{
    if(Story.GetMode()!=SurvivalStory::Mode::Story) return TEXT("Rozwój dostępny w trybie fabularnym.");
    if(!DzHero::Discovered(I,Story)) return I==DzHero::Craft?
        TEXT("Wykonaj zadanie zbierackie mentora."):TEXT("Porozmawiaj z mentorem przy obozie.");
    if(P.Talents[I]==5) return TEXT("Cała gałąź opanowana.");
    if(!P.Eligible(I))return I==DzHero::Battle?TEXT("Kolejny punkt po awansie."):TEXT("Zdobądź więcej praktyki.");
    return TEXT("END   Naucz się na stałe   /   1 punkt za +5 pkt proc.");
}
}

/** Draw a charcoal and tarnished brass field ledger at the viewport's limiting scale. */
void ASurvivalHUD::DrawHeroSheet(const ASurvivalCharacter& Player)
{
    if(DrawSkillAtlas(Player)) return;
    const auto& P=Player.Inventory->HeroStats();
    const auto& Story=Player.Inventory->GetStory();
    const int Selected=Player.HeroSelection;
    const float S=FMath::Min(Canvas->SizeX/820.f,Canvas->SizeY/590.f);
    const float X=(Canvas->SizeX-750*S)*.5f,Y=(Canvas->SizeY-540*S)*.5f;
    const FLinearColor Gold(.92f,.61f,.25f),Ink(.019f,.017f,.014f,.98f),Bone(.87f,.82f,.7f),Ash(.54f,.56f,.5f);
    /** Position text in ledger coordinates. */
    const auto Label=[&](const FString& Value,float A,float B,FLinearColor Color,float Size=1.15f){
        DrawText(Value,Color,X+A*S,Y+B*S,nullptr,Size*S);
    };
    DrawRect(Ink,X,Y,750*S,540*S);
    DrawRect(Gold,X,Y,750*S,2*S);
    Label(Player.AttributesOpen?TEXT("BLIZNY OCALAŁEGO"):TEXT("KSIĘGA OCALAŁEGO"),28,21,Gold,1.55f);
    Label(FString::Printf(TEXT("Poziom %d    /    Punkty %d"),P.Level(),Player.AttributesOpen?P.AttributePoints():P.Free()),464,24,Bone);
    const FString XP=P.Level()==50?FString::Printf(TEXT("%d PD   /   Najwyższy poziom"),P.Total()):
        FString::Printf(TEXT("%d / %d PD    ·    Następny poziom %d"),P.Total(),10*P.Level(),P.Level()+1);
    Label(XP,28,58,Bone);
    const auto Current=Player.Vitals->GetVitals();
    Label(FString::Printf(TEXT("Zdrowie %.0f   Energia %.0f"),Current.Health,Current.Stamina),424,58,Ash,1.f);
    if(Player.AttributesOpen==2){
        const TCHAR* Wild[]={TEXT("Survival"),TEXT("Zbieractwo"),TEXT("Mobilność"),TEXT("Regeneracja")};
        for(int I=0;I<4;++I) Label(FString::Printf(TEXT("%s   %d/5    Punkty  %d"),Wild[I],P.Field[I],P.Budget(I)),32,130+I*57,I==Selected?Gold:Bone);
        Label(TEXT("END   Rozwiń     PgDn   Talenty"),30,501,Bone);
        return;
    }
    if(Player.AttributesOpen){
        DrawAttributeTree(Player,X,Y,S);
        return;
    }
    Label(TEXT("Ranga"),280,101,Ash);
    Label(TEXT("Praktyka"),385,101,Ash);
    Label(TEXT("Talent"),543,101,Ash);
    Label(TEXT("Efekt"),650,101,Ash);
    for(int I=0;I<DzHero::Count;++I){
        const float Top=130+I*47;
        const int R=P.Rank(I);
        const bool Known=DzHero::Discovered(I,Story);
        if(Selected==I) DrawRect(FLinearColor(.16f,.09f,.04f),X+18*S,Y+Top*S,714*S,42*S);
        const FLinearColor Tint=Known?(Selected==I?Gold:Bone):Ash;
        Label(DzHeroPanel::Rows[I].Name,30,Top+8,Tint);
        Label(Known?FString::Printf(TEXT("%d / 5"),R):FString(TEXT("—")),280,Top+8,Tint);
        Label(R==5?FString(TEXT("150 MAX")):FString::Printf(TEXT("%d / %d"),P.Practice[I],DzHero::Threshold[R+1]),385,Top+8,Tint);
        Label(FString::Printf(TEXT("%d / 5"),P.Talents[I]),543,Top+8,Tint);
        Label(FString::Printf(TEXT("%d%%"),P.Bonus(I)),650,Top+8,Tint);
    }
    const auto& Row=DzHeroPanel::Rows[Selected];
    Label(Row.Talent,30,328,Gold,1.36f);
    Label(FString::Printf(TEXT("%s o %d%%."),Row.Effect,P.Bonus(Selected)),30,359,Bone);
    if(P.Rank(Selected)==5) Label(TEXT("Osiągnięto najwyższą rangę."),30,390,Ash);
    else if(Selected==DzHero::Craft && DzHero::Discovered(Selected,Story))
        Label(FString::Printf(TEXT("Udane wykonanie przedmiotu   +%d PD"),P.RewardFor(Selected,1)),30,390,Ash);
    else if(Selected==DzHero::Ore && DzHero::Discovered(Selected,Story))
        Label(FString::Printf(TEXT("Odbierz urobek ze złoża   +%d PD"),P.RewardFor(Selected,1)),30,390,Ash);
    else if(DzHero::Discovered(Selected,Story)) Label(Row.Gain,30,390,Ash);
    else Label(TEXT("Najpierw potrzebujesz wiedzy."),30,390,Ash);
    Label(DzHeroPanel::Hint(P,Selected,Story),30,427,Gold);
    Label(TEXT("Ranga +1 pkt proc.   •   Praktyka rozwija zawody."),30,463,Ash,1.f);
    Label(TEXT("[  ]   Wybór     PgDn   Cechy     Insert   Zamknij"),30,501,Bone);
}

namespace DzHeroPanel {
/** A branch's three steps describe the cost, the permanent effect and its mastery. */
struct Branch {const TCHAR* Name; const TCHAR* Title; const TCHAR* Effect; const TCHAR* Master;};
static const Branch Paths[]={
    {TEXT("Siła"),TEXT("Ostatni cios"),TEXT("+4% obrażeń w zwarciu za stopień."),
     TEXT("Przy zdrowiu do 35 pkt zadajesz łącznie +20% obrażeń.")},
    {TEXT("Zręczność"),TEXT("Cisza przed świtem"),TEXT("+4% obrażeń pocisków za stopień."),
     TEXT("Przy energii od 70 pkt pociski zadają łącznie +20%.")},
    {TEXT("Wytrzymałość"),TEXT("Głód nie ma twarzy"),TEXT("Każdy stopień obniża koszt sprintu o 4 pkt proc."),
     TEXT("Głód i odwodnienie odbierają 1,5 zamiast 2 pkt zdrowia/s.")},
    {TEXT("Inteligencja"),TEXT("Wiedza z popiołów"),TEXT("+1 PD za każdy stopień przy udanym wytwarzaniu."),
     TEXT("Odczytujesz ślady rud. Urobek daje 7 zamiast 5 PD.")}
};
static_assert(UE_ARRAY_COUNT(Paths)==DzHero::TraitCount,"Missing attribute");

/** Display the actual next requirement without committing an irreversible choice. */
static FString AttributeHint(const DzHero::Progress& P,int I,const SurvivalStory::Model& Story){
    if(!DzHero::Discovered(DzHero::Wood,Story)) return TEXT("W trybie fabularnym porozmawiaj z mentorem.");
    if(!P.Required(I)) return TEXT("Mistrzostwo osiągnięte.");
    if(P.Level()<P.Required(I)) return FString::Printf(TEXT("Kolejny stopień od poziomu %d."),P.Required(I));
    if(!P.AttributePoints()) return P.Level()==50?TEXT("Wszystkie punkty rozdane."):TEXT("Awans da ci kolejny punkt cechy.");
    return TEXT("END   Wydaj 1 punkt na stałe.");
}
}

/** Four connected paths. Filled brass nodes are owned, red iron marks the next choice. */
void ASurvivalHUD::DrawAttributeTree(const ASurvivalCharacter& Player,float X,float Y,float S)
{
    const auto& P=Player.Inventory->HeroStats();
    const int Selected=Player.HeroSelection;
    const FLinearColor Gold(.94f,.65f,.29f),Bone(.88f,.83f,.73f),Ash(.58f,.57f,.51f);
    /** Draw a ledger label in resolution-independent coordinates. */
    const auto Print=[&](const FString& Value,float A,float B,FLinearColor Tint,float Scale=1.1f){
        DrawText(Value,Tint,X+A*S,Y+B*S,nullptr,Scale*S);
    };
    Print(TEXT("CECHA"),32,99,Ash);
    Print(TEXT("Poz. 1"),248,99,Ash);
    Print(TEXT("Poz. 3"),354,99,Ash);
    Print(TEXT("Poz. 5"),460,99,Ash);
    Print(TEXT("Premia"),588,99,Ash);
    for(int I=0;I<DzHero::TraitCount;++I){
        const int Tier=P.Attributes[I];
        const float Top=131+I*46;
        if(I==Selected) DrawRect(FLinearColor(.15f,.065f,.035f),X+18*S,Y+Top*S,714*S,41*S);
        Print(DzHeroPanel::Paths[I].Name,32,Top+8,I==Selected?Gold:Bone);
        DrawRect(Ash,X+269*S,Y+(Top+20)*S,212*S,2*S);
        for(int J=0;J<5;++J){
            const float Left=X+(260+53*J)*S;
            DrawRect(J<Tier?Gold:Ash,Left,Y+(Top+10)*S,21*S,21*S);
            if(J>=Tier) DrawRect(J==Tier && I==Selected?FLinearColor(.36f,.08f,.03f):FLinearColor(.025f,.02f,.017f),
                Left+3*S,Y+(Top+13)*S,15*S,15*S);
        }
        Print(I==DzHero::Intellect?FString::Printf(TEXT("+%d PD"),Tier):
            FString::Printf(TEXT("%s%d%%"),I==DzHero::Endurance?TEXT("−"):TEXT("+"),4*Tier),592,Top+8,Bone);
    }
    const auto& Row=DzHeroPanel::Paths[Selected];
    Print(FString::Printf(TEXT("%s   •   %d/5"),Row.Title,P.Attributes[Selected]),30,323,Gold,1.32f);
    Print(Row.Effect,30,356,Bone);
    Print(TEXT("MISTRZOSTWO   /   III"),30,389,Ash,.95f);
    Print(Row.Master,30,411,P.Attributes[Selected]>=3?Gold:Bone,1.f);
    Print(DzHeroPanel::AttributeHint(P,Selected,Player.Inventory->GetStory()),30,452,Gold);
    Print(TEXT("[  ]   Wybór     PgDn   Talenty     Insert   Zamknij"),30,501,Bone);
}
