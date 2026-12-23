#include "SurvivalHUD.h"
#include "SurvivalBrood.h"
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

/** Draws one HUD progress bar with a contrasting background and value label. */
void ASurvivalHUD::DrawVital(const FString& Label, float Value, float Y, const FLinearColor& Color)
{
    const float SafeValue = FMath::Clamp(Value, 0.f, 100.f);
    DrawRect(FLinearColor(0.042f, 0.027f, 0.016f, 0.91f), 24.f, Y, 244.f, 23.f);
    DrawRect(FLinearColor(.71f,.49f,.2f),24.f,Y,2.f,23.f);
    DrawRect(Color, 29.f, Y + 18.f, 2.34f * SafeValue, 4.f);
    DrawText(FString::Printf(TEXT("%s  %.0f/100"), *Label, SafeValue), FLinearColor(.98f,.85f,.61f), 32.f, Y + 1.f, nullptr, 1.f, false);
}

/** Samples the local player's live component and displays four readable bars. */
void ASurvivalHUD::DrawHUD()
{
    Super::DrawHUD();
    // Display only real transfers and durability changes. Keep the enemy faces clear.
    const auto* OwnerPC=GetOwningPlayerController();
    const auto* Hero=OwnerPC?Cast<ASurvivalCharacter>(OwnerPC->GetPawn()):nullptr;
    if(Canvas && Hero && !Hero->GearHistory.IsEmpty() && !Hero->MenuVisible &&
        !Hero->bInventoryOpen && GetWorld()->GetTimeSeconds()<Hero->GearUntil){
        const float Zoom=FMath::Clamp(Canvas->SizeX/1350.f,.75f,1.5f);
        const float BaseY=Canvas->SizeY-(Hero->BattleLive?124.f:220.f)*Zoom;
        int32 Row=0;
        for(const auto& Line:Hero->GearHistory){
            const float Y=BaseY+Row*33*Zoom;
            DrawRect(FLinearColor(.009f,.012f,.014f,.87f),27*Zoom,Y,460*Zoom,31*Zoom);
            DrawRect(FLinearColor(.79f,.43f,.12f),27*Zoom,Y,3*Zoom,31*Zoom);
            DrawText(Line,Row+1==Hero->GearHistory.Num()?FLinearColor(1.f,.81f,.46f):FLinearColor(.82f,.83f,.8f),
                39*Zoom,Y+6*Zoom,nullptr,1.16f*Zoom);
            ++Row;
        }
    }
    // Opt-in inset uses the inventory camera, never an illustrative armour icon.
    if(Canvas && Hero && Hero->BattleLive && FParse::Param(FCommandLine::Get(),TEXT("DZKitReview"))){
        if(auto* Image=Hero->GetPreviewTexture()){
            const float W=Canvas->SizeX*.15f,X=Canvas->SizeX-W-32.f;
            DrawRect(FLinearColor(.025f,.032f,.037f,.92f),X-4,28,W+8,W*1.25f+46);
            DrawTexture(Image,X,32,W,W*1.25f,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            DrawText(TEXT("GRACZ   /   EKWIPUNEK"),FLinearColor(.93f,.74f,.43f),X+12,39+W*1.25f,nullptr,1.3f);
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
            DrawRect(Color,G.X+X*G.S,G.Y+Y*G.S,W*G.S,H*G.S);
        };
        const auto Text=[&](const TCHAR* Msg,float X,float Y,float Size,FLinearColor Color){
            DrawText(Msg,Color,G.X+X*G.S,G.Y+Y*G.S,nullptr,Size*G.S);
        };
        DrawRect(FLinearColor(0,0,0,.62),0,0,Canvas->SizeX,Canvas->SizeY);
        Box(0,0,800,600,FLinearColor(.015,.026,.025,.97));
        Box(0,0,800,4,Gold);
        Text(TEXT("DZIKIE ZIEMIE"),32,23,1.9f,Gold);
        Text(TEXT("PAUZA    /    STEROWANIE"),495,32,1.2f,Light);
        Box(32,77,736,1,FLinearColor(.18,.16,.12));
        const TCHAR* Keys[]={TEXT("WASD"),TEXT("Shift / Ctrl"),TEXT("Spacja"),TEXT("E"),TEXT("Tab / I"),TEXT("F / Enter"),TEXT("1–4 / 5–6"),TEXT("7–8 / 0"),TEXT("J / F2"),TEXT("F5 / F6"),TEXT("B"),TEXT("LPM"),TEXT("PPM"),TEXT("F / ŚPM"),TEXT("Strzałki"),TEXT("Enter / Q"),TEXT("R / X / H"),TEXT("L"),TEXT("F8 / Shift"),TEXT("O / F10")};
        const TCHAR* Info[]={TEXT("Ruch"),TEXT("Sprint / kucanie"),TEXT("Skok"),TEXT("Interakcja, drzwi, winda"),TEXT("Plecak"),TEXT("Użyj przedmiotu"),TEXT("Skróty / topór i kilof"),TEXT("Broń / puste ręce"),TEXT("Dziennik / osada"),TEXT("Zapis / odczyt w kreatorze"),TEXT("Młotek budowlany"),TEXT("Wybierz projekt lub postaw"),TEXT("Budowa / rozbiórka"),TEXT("Katalog / pobierz wzór"),TEXT("Projekt i kategoria"),TEXT("Wybierz / materiał"),TEXT("Obrót, rozbiórka, naprawa"),TEXT("Materiały w demo"),TEXT("Wsiądź, zsiądź / galop"),TEXT("Pogoda / widok IK")};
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

    if(Character->AvatarRow()>=0) {DrawStyle(*Character);DrawText(TEXT("Esc   Menu i wyjście"),FLinearColor::White,16,12);return;}
    if(!Character->BuildPointer()) DrawText(TEXT("Esc   Menu i sterowanie"),FLinearColor::White,24,168);
    const FString Panel=Character->TownText();
    if(!Panel.IsEmpty()){
        float LineY=55;
        TArray<FString> Rows;
        Panel.ParseIntoArrayLines(Rows);
        DrawRect(FLinearColor(.025f,.03f,.025f,.96f),16,40,Canvas->SizeX-32,Rows.Num()*26.f+30.f);
        for(const FString& Row:Rows){
            DrawText(Row,FLinearColor(.94f,.84f,.62f),32,LineY,nullptr,1.05f);
            LineY+=26;
        }
        return;
    }
    const FSurvivalVitals Data = Character->Vitals->GetVitals();
    if(!Character->BuildPointer()){
    DrawVital(TEXT("HEALTH"), Data.Health, 25.f, FLinearColor(0.75f, 0.16f, 0.17f));
    DrawVital(TEXT("FOOD"), Data.Hunger, 53.f, FLinearColor(0.85f, 0.56f, 0.12f));
    DrawVital(TEXT("WATER"), Data.Thirst, 81.f, FLinearColor(0.10f, 0.47f, 0.87f));
    DrawVital(TEXT("STAMINA"), Data.Stamina, 109.f, FLinearColor(0.17f, 0.76f, 0.36f));
    /** Display the replicated world clock alongside the existing survival bars. */
    for (TActorIterator<ASurvivalClimateDirector> It(GetWorld()); It; ++It)
    {
        const FSurvivalClimateView Climate = It->GetClimate();
        const int32 Hour = FMath::FloorToInt(Climate.Hour);
        const int32 Minute = FMath::FloorToInt((Climate.Hour - Hour) * 60.f);
        DrawText(FString::Printf(TEXT("Year %d | Day %d/40 | %02d:%02d | %s | %s"),
            Climate.Year, Climate.DayOfYear, Hour, Minute, *Climate.Season.ToString(),
            *Climate.Weather.ToString()), FLinearColor(0.78f, 0.87f, 0.92f), 24.f, 145.f);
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
                    DrawRect(Color,G.X+X*G.S,G.Y+Y*G.S,W*G.S,H*G.S);
                };
                const auto Label=[&](float X,float Y,FString Msg,float Size,FLinearColor Color){
                    DrawText(Msg,Color,G.X+X*G.S,G.Y+Y*G.S,nullptr,Size*G.S);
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
                    DrawRect(FLinearColor(.025f,.032f,.024f,.94f),Canvas->SizeX*.5f-210,24,420,32);
                    DrawText(FString::Printf(TEXT("Y   Rząd %d / 3     %d m²    |   %s"),Character->Strip,4*Character->Strip,*Costs),FLinearColor(.96f,.81f,.46f),Canvas->SizeX*.5f-198,32);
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
                    DrawRect(FLinearColor(0,0,0,.24),0,0,Canvas->SizeX,Canvas->SizeY);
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
                        Label(TipX+19,TipY+232,Num?FString::Printf(TEXT("Możesz postawić   × %d"),Num):FString(TEXT("Brak materiałów")),1.03f,Num?Jade:Rust);
                    }
                    return;
                }

                const int Id=int(Character->SelectedProject());
                const int Num=Character->Affordable(Id);
                const float Y=Canvas->SizeY-105*G.S;
                DrawRect(Ink,G.X,Y,960*G.S,90*G.S);
                DrawRect(Character->Removing?Rust:Gold,G.X,Y,5*G.S,90*G.S);
                const FString Title=Character->Removing?FString::Printf(TEXT("ROZBIÓRKA    /    %s"),Aim?Names[int(Aim->GetPiece())]:TEXT("Wskaż swoją konstrukcję")):
                    FString::Printf(TEXT("BUDOWA    /    %s    /    %s     × %d"),Names[Id],Finishes[Character->BuildFinish],Num);
                DrawText(Title,Character->Removing?Rust:Num?Gold:Rust,G.X+22*G.S,Y+12*G.S,nullptr,1.22f*G.S);
                DrawText(TEXT("F    Katalog"),Paper,G.X+810*G.S,Y+12*G.S,nullptr,1.22f*G.S);
                DrawText(Character->GetBuildHint(),Paper,G.X+22*G.S,Y+52*G.S,nullptr,1.07f*G.S);
                if(Aim){
                    const auto Piece=Aim->GetPiece();
                    const int Finish=Aim->Surface(),Limit=SurvivalBuild::Strength(Piece,Finish);
                    const int Left=Limit-Aim->Wear;
                    const FLinearColor Tone=Left*3<=Limit?Rust:Aim->Wear?Gold:Jade;
                    const float Top=Y-98*G.S;
                    DrawRect(Ink,G.X,Top,600*G.S,60*G.S);
                    DrawRect(Tone,G.X,Top,4*G.S,60*G.S);
                    DrawText(FString::Printf(TEXT("%s   /   %s"),Names[int(Piece)],Finishes[Finish]),Paper,G.X+16*G.S,Top+7*G.S,nullptr,1.05f*G.S);
                    DrawRect(FLinearColor(.07,.09,.08),G.X+16*G.S,Top+39*G.S,218*G.S,6*G.S);
                    DrawRect(Tone,G.X+16*G.S,Top+39*G.S,218*G.S*Left/Limit,6*G.S);
                    DrawText(FString::Printf(TEXT("%d / %d HP"),Left,Limit),Tone,G.X+249*G.S,Top+31*G.S,nullptr,1.f*G.S);
                    const auto Core=SurvivalBuild::Price(Piece,Finish,0).Material;
                    const int Stock=Inv->CountItem(ESurvivalItem(Core));
                    DrawText(Aim->Wear?TEXT("H   Napraw"):TEXT("Pełna wytrzymałość"),Aim->Wear?Gold:Jade,G.X+391*G.S,Top+7*G.S,nullptr,1.05f*G.S);
                    if(Aim->Wear) DrawText(FString::Printf(TEXT("%s   %d / 1"),Supply(Core),Stock),Stock?Paper:Rust,G.X+391*G.S,Top+31*G.S,nullptr,1.f*G.S);
                }
                if(Inv->NoticeFresh()){
                    DrawRect(Ink,G.X,Y-33*G.S,600*G.S,28*G.S);
                    DrawText(Inv->GetNotice(),Gold,G.X+16*G.S,Y-27*G.S,nullptr,1.f*G.S);
                }
                DrawRect(Paper,Canvas->SizeX*.5f-6,Canvas->SizeY*.5f,13,1);
                DrawRect(Paper,Canvas->SizeX*.5f,Canvas->SizeY*.5f-6,1,13);
                return;
            }
            if(Character->Valley.IsValid()){
                DrawValley(*Character);
                if(Character->Atlas) return;
            }
            DrawQuickBar(*Character);
            DrawStory(*Character);
            DrawTracker(*Character);
            DrawDuel(*Character);

            const auto* Pack=Character->Inventory.Get();
            const float Bottom=Canvas->SizeY-78.f;
            const float Width=FMath::Min(620.f,Canvas->SizeX-32.f);
            DrawRect(FLinearColor(.025f,.017f,.012f,.85f),16,Bottom-52,Width,50);
            const FString Hint=Character->IsBuildMode()?Character->GetBuildHint():
                FString::Printf(TEXT("%s   |   9 Utility   0 Hands   B Build   Tab Pack   F Use   |   %.1f / 30 kg"),*Character->GetToolName(),Pack->GetWeight()/1000.f);
            DrawText(Hint,FLinearColor(.98f,.87f,.68f),24,Bottom-49,nullptr,.94f);
            if(Pack->NoticeFresh()) DrawText(Pack->GetNotice(),FLinearColor(.94f,.77f,.39f),24,Bottom-27,nullptr,.95f);
            const FString Prompt=Character->GetHarvestPrompt();
            if(!Prompt.IsEmpty()) {
                float TW=0,TH=0;
                GetTextSize(Prompt,TW,TH,nullptr,1.f);
                const float PX=(Canvas->SizeX-TW)*.5f,PY=Canvas->SizeY*.5f+22.f;
                DrawRect(FLinearColor(.025f,.018f,.012f,.89f),PX-11,PY-5,TW+22,TH+12);
                DrawText(Prompt,FLinearColor(1.f,.9f,.65f),PX,PY);
            }
            const float X=Canvas->SizeX*0.5f,Y=Canvas->SizeY*0.5f;
            if(Character->BuildPointer()) return;
            DrawRect(FLinearColor::White,X-5.f,Y,11.f,1.f);
            DrawRect(FLinearColor::White,X,Y-5.f,1.f,11.f);
        }
    }
}

/** Displays current chapter progress and learned skills without pausing the world. */
void ASurvivalHUD::DrawStory(const ASurvivalCharacter& Character)
{
    const auto* Inv=Character.Inventory.Get();
    if(!Inv || !Canvas) return;
    const auto& Story=Inv->GetStory();
    const float W=FMath::Min(390.f,Canvas->SizeX*.42f),X=Canvas->SizeX-W-20.f,Y=24.f;
    if(W<170.f) return;
    const float Scale=FMath::Min(1.f,W/350.f);
    const auto Step=Story.GetStage();
    const bool Expanded=Character.IsJournalOpen();
    if(Story.GetMode()==SurvivalStory::Mode::Sandbox) {
        DrawRect(FLinearColor(.043f,.029f,.019f,.90f),X,Y,W,65.f);
        DrawText(TEXT("SANDBOX | K Armory | All recipes"),FLinearColor(.96f,.79f,.43f),X+10.f,Y+10.f,nullptr,Scale);
        DrawText(TEXT("Story paused. Restart Play to resume."),FLinearColor::White,X+10.f,Y+33.f,nullptr,.86f*Scale);
        return;
    }
    const float H=Expanded?FMath::Min(475.f,Canvas->SizeY-95.f):155.f;
    if(H<145.f) return;
    DrawRect(FLinearColor(.043f,.029f,.019f,.94f),X,Y,W,H);
    DrawRect(FLinearColor(.55f,.42f,.20f),X,Y,3.f,H);
    DrawText(SurvivalStory::IsChapterThree(Step)?TEXT("CHAPTER III | THE SETTLEMENT"):SurvivalStory::IsChapterTwo(Step)?TEXT("CHAPTER II | CRAFTSMANSHIP"):TEXT("CHAPTER I | FIRST STEPS"),FLinearColor(.91f,.77f,.43f),X+11.f,Y+8.f,nullptr,Scale);
    DrawText(UTF8_TO_TCHAR(SurvivalStory::Title(Step)),FLinearColor::White,X+11.f,Y+30.f,nullptr,Scale);
    DrawText(UTF8_TO_TCHAR(SurvivalStory::Objective(Step)),FLinearColor(.80f,.88f,.84f),X+11.f,Y+51.f,nullptr,.90f*Scale);
    FString Detail;
    if(Step==SurvivalStory::Stage::Gather) {
        Detail=FString::Printf(TEXT("Wood %d/%d | Bark %d/%d"),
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
            const TCHAR* Direction=FMath::Abs(F)>=FMath::Abs(R)?(F>=0?TEXT("ahead"):TEXT("behind")):(R>=0?TEXT("right"):TEXT("left"));
            Detail=FString::Printf(TEXT("Mentor: %.1f m | %s"),Offset.Size2D()/100.,Direction);
            const FVector Projected=Project(Mentor+FVector(0,0,198));
            if(Projected.Z>0.f && Projected.X>36.f && Projected.X<Canvas->SizeX-36.f && Projected.Y>10.f && Projected.Y<Canvas->SizeY-30.f)
            {
                DrawRect(FLinearColor(.025f,.019f,.012f,.82f),Projected.X-36.f,Projected.Y-3.f,72.f,20.f);
                DrawText(TEXT("MENTOR"),FLinearColor(.98f,.80f,.38f),Projected.X-25.f,Projected.Y,nullptr,.90f);
            }
        } else Detail=TEXT("Mentor missing - place NPC or use F9 sandbox.");
    } else if(Step==SurvivalStory::Stage::CraftHammer) {
        Detail=FString::Printf(TEXT("Stone %d/2 | Branch %d/1 | Rope %d/1"),
            FMath::Min(Inv->CountItem(ESurvivalItem::Stone),2),FMath::Min(Inv->CountItem(ESurvivalItem::Branch),1),FMath::Min(Inv->CountItem(ESurvivalItem::Rope),1));
    } else if(Step==SurvivalStory::Stage::BuildWorkshop) {
        Detail=FString::Printf(TEXT("Wood %d/8 | Stone %d/4"),
            FMath::Min(Inv->CountItem(ESurvivalItem::Wood),8),FMath::Min(Inv->CountItem(ESurvivalItem::Stone),4));
    } else if(Step==SurvivalStory::Stage::ExpeditionOre) {
        Detail=FString::Printf(TEXT("Iron %d/2 | Copper %d/2"),
            FMath::Min(Inv->CountItem(ESurvivalItem::IronOre),2),FMath::Min(Inv->CountItem(ESurvivalItem::CopperOre),2));
    } else Detail=FString::Printf(TEXT("Objectives completed: %d / %d"),SurvivalStory::JournalProgress(Step),
        SurvivalStory::JournalEnd(Step)-SurvivalStory::JournalFirst(Step));
    DrawText(Detail,FLinearColor(.84f,.92f,.65f),X+11.f,Y+74.f,nullptr,.88f*Scale);
    DrawText(TEXT("J Journal | F9 Sandbox (session only) | K Armory"),FLinearColor(.66f,.74f,.72f),X+11.f,Y+99.f,nullptr,.83f*Scale);
    if(!Expanded) return;
    const float Room=H-140.f;
    const int32 Rows=SurvivalStory::JournalEnd(Step)-SurvivalStory::JournalFirst(Step)+
        static_cast<int32>(SurvivalStory::Skill::Count)+2;
    const float Row=FMath::Min(22.f,Room/FMath::Max(1,Rows));
    float Line=Y+123.f;
    DrawText(TEXT("OBJECTIVES"),FLinearColor(.90f,.77f,.46f),X+11.f,Line,nullptr,.85f*Scale);Line+=Row;
    for(int32 I=SurvivalStory::JournalFirst(Step);I<SurvivalStory::JournalEnd(Step);++I) {
        const auto Target=static_cast<SurvivalStory::Stage>(I);
        const bool Done=Story.Completed(Target),Active=Target==Step;
        const FString Text=FString(Done?TEXT("[x] "):Active?TEXT("> "):TEXT("[ ] "))+UTF8_TO_TCHAR(SurvivalStory::Title(Target));
        DrawText(Text,Done?FLinearColor(.52f,.80f,.55f):Active?FLinearColor::White:FLinearColor(.52f,.59f,.59f),X+11.f,Line,nullptr,.83f*Scale);
        Line+=Row;
    }
    DrawText(TEXT("KNOWLEDGE"),FLinearColor(.90f,.77f,.46f),X+11.f,Line,nullptr,.85f*Scale);Line+=Row;
    for(int32 I=0;I<static_cast<int32>(SurvivalStory::Skill::Count);++I) {
        const auto Skill=static_cast<SurvivalStory::Skill>(I);const bool Learned=Story.Knows(Skill);
        DrawText(FString(Learned?TEXT("[x] "):TEXT("[ ] "))+UTF8_TO_TCHAR(SurvivalStory::SkillName(Skill)),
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
    if(SurvivalInventory::OrcGear(SurvivalInventory::Item(ItemID)))return GetItemIcon(int32(ESurvivalItem::FiberVest));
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
    const FLinearColor Border=Marked?FLinearColor(0.20f,0.85f,0.6f):Selected?FLinearColor(0.95f,0.72f,0.28f):FLinearColor(.23f,.18f,.12f);
    DrawRect(Border,X,Y,W-4.f,H-4.f);
    DrawRect(FLinearColor(.052f,.041f,.029f,.97f),X+2.f,Y+2.f,W-8.f,H-8.f);
    DrawText(FString::FromInt(Index+1),FLinearColor(0.58f,0.68f,0.68f),X+7.f,Y+5.f,nullptr,0.85f);
    if(Stack.Count<=0) { DrawText(TEXT("-"),FLinearColor(0.42f,0.48f,0.48f),X+W*0.5f,Y+H*0.44f); return; }
    const ESurvivalItem Type=static_cast<ESurvivalItem>(Stack.Type);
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
        const FString Label=USurvivalInventoryComponent::ItemName(Type);
        const float FontScale=FMath::Min(.98f,(W-16.f)/(Label.Len()*7.f+1));
        if(auto* Icon=GetItemIcon(static_cast<int32>(Type)))
            DrawTexture(Icon,X+(W-Size)*.5f,Y+H*.17f,Size,Size,0,0,1,1,Hue);
        else DrawRect(Color,X+W*.42f,Y+H*.28f,W*.16f,H*.22f);
        DrawText(Label,FLinearColor::White,X+7,Y+H*.68f,nullptr,FontScale);
        DrawText(FString::Printf(TEXT("x%d"),Stack.Count),FLinearColor(.99f,.8f,.45f),X+W-34,Y+5,nullptr,.94f);
        return;
    }
    const float IconSize=FMath::Min3(28.f,W*.32f,H*.47f);
    float LabelX=X+22.f;
    if(auto* Icon=GetItemIcon(static_cast<int32>(Type))) {
        DrawTexture(Icon,X+6.f,Y+H*.40f,IconSize,IconSize,0,0,1,1,Hue);
        LabelX=X+IconSize+9.f;
    } else DrawRect(Color,X+9.f,Y+H*0.38f,8.f,H*0.35f);
    const FString Name=USurvivalInventoryComponent::ItemName(Type);
    const float LabelWidth=FMath::Max(10.f,X+W-8.f-LabelX);
    const float NameScale=FMath::Min(.9f,LabelWidth/FMath::Max(1.f,Name.Len()*6.f));
    DrawText(Name,FLinearColor::White,LabelX,Y+H*0.30f,nullptr,NameScale);
    DrawText(FString::Printf(TEXT("x%d"),Stack.Count),FLinearColor(0.83f,0.88f,0.88f),LabelX,Y+H*0.62f,nullptr,0.80f);
}

/** Render four backpack slots and four equipped items in keyboard order. */
void ASurvivalHUD::DrawQuickBar(const ASurvivalCharacter& Character)
{
    const float W=FMath::Min(108.f,(Canvas->SizeX-20.f)/8.f);
    const float X=(Canvas->SizeX-W*8.f)*.5f;
    const float Y=Canvas->SizeY-72.f;
    for(int32 I=0;I<4;++I) DrawSlot(Character,I,X+I*W,Y,W,58.f);
    const TCHAR* Labels[]={TEXT("Axe"),TEXT("Pickaxe"),TEXT("Weapon I"),TEXT("Weapon II")};
    const int32 Active=Character.ActiveGearSlot();
    for(int32 Key=5;Key<=8;++Key) {
        const float Left=X+(Key-1)*W;
        const int32 Slot=static_cast<int32>(SurvivalEquipment::QuickGear(Key));
        const auto Item=Character.Inventory->GetWorn(Slot);
        const bool Equipped=Item!=ESurvivalItem::None;
        const FLinearColor Gold(.98f,.73f,.29f);
        DrawRect(Active==Slot?Gold:FLinearColor(.32f,.23f,.13f),Left,Y,W-4,54);
        DrawRect(FLinearColor(.055f,.036f,.024f,.96f),Left+2,Y+2,W-8,50);
        DrawText(FString::FromInt(Key),Gold,Left+6,Y+4,nullptr,.85f);
        if(Equipped) if(auto* Icon=GetItemIcon(static_cast<int32>(Item)))
            DrawTexture(Icon,Left+W*.5f-14,Y+4,26,26,0,0,1,1,FLinearColor::White);
        const FString Label=Equipped?USurvivalInventoryComponent::ItemName(Item):FString(Labels[Key-5]);
        DrawText(Label,Equipped?FLinearColor::White:FLinearColor(.58f,.52f,.45f),Left+6,Y+33,nullptr,
            FMath::Min(.88f,(W-16.f)/FMath::Max(1.f,Label.Len()*6.f)));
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
    const float H=FMath::Min(650.f,Canvas->SizeY*.91f);
    if(W<560.f || H<360.f) {
        DrawText(TEXT("Enlarge viewport to open backpack"),FLinearColor::White,20,180);
        return;
    }
    const float X=(Canvas->SizeX-W)*.5f,Y=(Canvas->SizeY-H)*.5f;
    const float Pad=14.f,Gap=10.f,LeftW=(W-2*Pad-2*Gap)*.40f,MiddleW=(W-2*Pad-2*Gap)*.24f;
    const float RightW=W-2*Pad-2*Gap-LeftW-MiddleW;
    const float Left=X+Pad,Mid=Left+LeftW+Gap,Right=Mid+MiddleW+Gap;
    const float Scale=FMath::Min3(1.f,W/1000.f,H/540.f);
    auto* Inv=Character.Inventory.Get();
    if(!Inv) return;
    DrawRect(FLinearColor(.026f,.019f,.015f,.985f),X,Y,W,H);
    DrawRect(FLinearColor(.66f,.43f,.16f),X,Y,W,3.f);
    DrawText(TEXT("BACKPACK"),FLinearColor::White,Left,Y+14.f,nullptr,1.3f*Scale);
    const float Mass=Inv->GetWeight()/1000.f;
    DrawText(FString::Printf(TEXT("%d/12 slots | %.2f / 30 kg"),Inv->GetUsedSlots(),Mass),FLinearColor(.81f,.87f,.85f),Left,Y+43.f,nullptr,Scale);
    DrawRect(FLinearColor(.13f,.19f,.20f),Left,Y+64.f,LeftW,6.f);
    DrawRect(Mass>=27.f?FLinearColor(.94f,.35f,.13f):FLinearColor(.21f,.65f,.42f),Left,Y+64.f,LeftW*FMath::Clamp(Mass/30.f,0.f,1.f),6.f);
    GridX=Left; GridY=Y+81.f; CellW=LeftW/4.f; CellH=(H-190.f)/3.f;
    bGridVisible=true;
    for(int32 I=0;I<SurvivalInventory::Slots;++I) DrawSlot(Character,I,GridX+(I%4)*CellW,GridY+(I/4)*CellH,CellW,CellH);
    const float Footer=GridY+3.f*CellH+6.f;
    DrawRect(FLinearColor(.21f,.14f,.065f),GridX+LeftW-105,GridY-71,105,26);
    DrawText(TEXT("Merge stacks"),FLinearColor(.99f,.85f,.54f),GridX+LeftW-98,GridY-66,nullptr,.92f);
    const auto Current=Inv->GetSlot(Character.GetSelectedSlot());
    if(Current.Count>0) {
        const auto Kind=static_cast<ESurvivalItem>(Current.Type);
        DrawText(FString::Printf(TEXT("%s  x%d   |   %.2f kg   |   Total %d"),*USurvivalInventoryComponent::ItemName(Kind),
            Current.Count,SurvivalInventory::UnitGrams(Current.Type)*Current.Count/1000.f,Inv->CountItem(Kind)),
            FLinearColor(1.f,.82f,.48f),Left,Footer,nullptr,Scale);
    }
    FString ActionText=TEXT("RMB / F  Use or equip");
    if(Current.Type==SurvivalInventory::Item::Food || Current.Type==SurvivalInventory::Item::Water) {
        const auto Stats=Character.Vitals->GetVitals();
        const float Gain=SurvivalInventory::ServingGain(Current.Type,Stats.Hunger,Stats.Thirst);
        const bool Eating=Current.Type==SurvivalInventory::Item::Food;
        ActionText=Gain>0.f?FString::Printf(TEXT("RMB / F  %s +%.1f"),Eating?TEXT("Eat"):TEXT("Drink"),Gain):
            (Eating?TEXT("Already full"):TEXT("Not thirsty"));
    }
    DrawText(ActionText+TEXT("     M  Move     N  Split"),FLinearColor::White,Left,Footer+21.f,nullptr,.96f*Scale);
    DrawText(TEXT("G  Drop one     H  Drop stack     Tab  Close"),FLinearColor(.8f,.78f,.7f),Left,Footer+40.f,nullptr,.92f*Scale);

    DrawText(TEXT("CHARACTER"),FLinearColor::White,Mid,Y+14.f,nullptr,1.2f*Scale);
    PreviewX=Mid; PreviewY=Y+43.f; PreviewW=MiddleW; PreviewH=FMath::Min(H*.31f,MiddleW*1.25f);
    DrawRect(FLinearColor(.04f,.07f,.075f),PreviewX,PreviewY,PreviewW,PreviewH);
    if(auto* Texture=Character.GetPreviewTexture()) {
        // Fit the 320:400 camera image without changing its aspect ratio.
        const float TW=FMath::Min(PreviewW,PreviewH*.8f),TH=TW*1.25f;
        DrawTexture(Texture,PreviewX+(PreviewW-TW)*.5f,PreviewY+(PreviewH-TH)*.5f,TW,TH,0,0,1,1,FLinearColor::White);
    } else DrawText(TEXT("Model unavailable"),FLinearColor(.7f,.76f,.75f),PreviewX+8.f,PreviewY+10.f,nullptr,.85f*Scale);
    DrawText(TEXT("V Rotate   P Character creator"),FLinearColor(.72f,.81f,.78f),Mid,PreviewY+PreviewH+3.f,nullptr,.82f*Scale);
    const float WornY=PreviewY+PreviewH+23.f;
    DrawText(FString::Printf(TEXT("EQUIPMENT | %.1f kg"),Inv->GetWornWeight()/1000.f),FLinearColor::White,Mid,WornY,nullptr,.92f*Scale);
    EquipX=Mid; EquipY=WornY+20.f; EquipW=MiddleW;
    EquipH=(Y+H-48.f-EquipY)/SurvivalEquipment::Slots;
    const auto Selected=Inv->GetSlot(Character.GetSelectedSlot());
    for(int32 I=0;I<SurvivalEquipment::Slots;++I) {
        const auto Slot=SurvivalEquipment::SlotAtRow(I);
        const int32 SlotID=static_cast<int32>(Slot);
        const auto Type=Inv->GetWorn(SlotID); const float Row=EquipY+I*EquipH;
        const bool Compatible=Selected.Count>0 && SurvivalEquipment::CanEquipInSlot(Selected.Type,Slot);
        DrawRect(Compatible?FLinearColor(.15f,.34f,.23f):FLinearColor(.075f,.058f,.042f),EquipX,Row,EquipW,EquipH-2.f);
        DrawText(USurvivalInventoryComponent::EquipmentSlotName(SlotID)+TEXT(": ")+USurvivalInventoryComponent::ItemName(Type),
            Type==ESurvivalItem::None?FLinearColor(.60f,.68f,.68f):FLinearColor(.87f,.94f,.84f),EquipX+6.f,Row+1.f,nullptr,.84f*Scale);
    }

    DrawText(TEXT("CRAFTING   /   Owned vs needed"),FLinearColor::White,Right,Y+14.f,nullptr,1.15f*Scale);
    CraftX=Right; CraftY=Y+69.f; CraftW=RightW; CraftH=(H-146.f)/SurvivalEquipment::RecipesPerPage;
    DrawRecipes(Character,Scale);
    DrawText(TEXT("LMB  Craft    Shift + LMB  Up to 5    Ctrl + LMB  Pin"),FLinearColor(.99f,.83f,.55f),Right,Y+H-66,nullptr,.88f*Scale);
    DrawText(Inv->GetNotice(),FLinearColor(.95f,.78f,.38f),Left,Y+H-34.f,nullptr,.95f*Scale);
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
    const TCHAR* State=Inv->CanCraft(Tracked)?TEXT("READY"):!Inv->GetStory().AllowsRecipe(Tracked)?TEXT("LOCKED"):
        Inv->HasIngredients(Tracked)?TEXT("NO ROOM"):TEXT("GATHER");
    DrawRect(FLinearColor(.034f,.023f,.015f,.92f),22,174,W,59);
    DrawText(FString::Printf(TEXT("%s    %s"),State,*USurvivalInventoryComponent::ItemName(Type)),FLinearColor(1,.8f,.42f),31,181);
    const FString Cost=Ingredients(Character,Tracked);
    DrawText(Cost,FLinearColor::White,31,205,nullptr,FMath::Min(.97f,(W-20)/(Cost.Len()*7.f+1)));
}

/** Recipe state and costs share the same source as the click transaction. */
void ASurvivalHUD::DrawRecipes(const ASurvivalCharacter& Character,float Scale)
{
    const auto* Inv=Character.Inventory.Get();
    const FLinearColor Gold(.98f,.78f,.42f),Mint(.53f,.94f,.66f),Muted(.8f,.76f,.69f);
    DrawRect(FLinearColor(.16f,.105f,.052f),CraftX,CraftY-28,CraftW,24);
    DrawText(FString::Printf(TEXT("<  Prev       %d / %d"),CraftPage+1,SurvivalEquipment::RecipePages),Gold,CraftX+9,CraftY-24,nullptr,Scale);
    DrawText(TEXT("Next  >"),Gold,CraftX+CraftW-65*Scale,CraftY-24,nullptr,Scale);
    for(int32 I=0;I<SurvivalEquipment::PageRows(CraftPage);++I) {
        const int32 ID=SurvivalEquipment::RecipeAtRow(CraftPage,I);
        const auto Type=static_cast<ESurvivalItem>(SurvivalEquipment::Definition(ID).Output);
        const bool Known=Inv->GetStory().AllowsRecipe(ID);
        const bool Learn=Inv->GetStory().CanLearnRecipe(ID);
        const int32 Limit=Inv->CraftLimit(ID);
        const float Row=CraftY+I*CraftH,Icon=FMath::Min(38.f,CraftH-10),TX=CraftX+Icon+13;
        DrawRect(Limit?FLinearColor(.048f,.15f,.085f):FLinearColor(.065f,.05f,.037f),CraftX,Row,CraftW,CraftH-3);
        if(ID==Tracked) DrawRect(Gold,CraftX,Row,4,CraftH-3);
        if(auto* Image=GetItemIcon(static_cast<int32>(Type))) DrawTexture(Image,CraftX+7,Row+4,Icon,Icon,0,0,1,1,FLinearColor::White);
        const FString Action=Limit?FString::Printf(TEXT("Max %d"),Limit):!Known?(Learn?TEXT("RMB Learn"):TEXT("Quest")):
            Inv->HasIngredients(ID)?TEXT("No room"):TEXT("Missing");
        const FString Title=USurvivalInventoryComponent::ItemName(Type);
        DrawText(Title,FLinearColor::White,TX,Row+3,nullptr,FMath::Min(Scale,(CraftW-Icon-22-75*Scale)/(Title.Len()*7.f+1)));
        DrawText(Action,Limit?Mint:Gold,CraftX+CraftW-74*Scale,Row+3,nullptr,.91f*Scale);
        const FString Detail=Known || Learn?Ingredients(Character,ID):FString(TEXT("Learn: "))+UTF8_TO_TCHAR(SurvivalStory::SkillName(SurvivalStory::RequiredForRecipe(ID)));
        DrawText(Detail,Muted,TX,Row+CraftH*.49f,nullptr,FMath::Min(.95f*Scale,(CraftW-Icon-22)/(Detail.Len()*7.f+1)));
    }
}

/** The row bounds exactly match the canvas layout. */
int32 ASurvivalHUD::StyleAt(float X,float Y) const
{
    if(StyleH<=0 || X<StyleX || X>=StyleX+StyleW || Y<StyleY) return -1;
    const int32 Index=FMath::FloorToInt((Y-StyleY)/StyleH);
    return Index<SurvivalAvatar::Count?Index:-1;
}

/** Scale a two-column profile editor to the available viewport. */
void ASurvivalHUD::DrawStyle(const ASurvivalCharacter& Character)
{
    if(Character.IsCreatingPlayer()) DrawRect(FLinearColor(.015f,.021f,.02f,1.f),0,0,Canvas->SizeX,Canvas->SizeY);
    const float S=FMath::Min3(1.3f,Canvas->SizeX/950.f,Canvas->SizeY/690.f);
    const float X=(Canvas->SizeX-904*S)*.5f,Y=(Canvas->SizeY-650*S)*.5f;
    const FLinearColor Gold(.98f,.77f,.41f);
    DrawRect(FLinearColor(.018f,.014f,.012f,.98f),X,Y,904*S,650*S);
    DrawRect(Gold,X,Y,904*S,2*S);
    DrawText(TEXT("CHARACTER   /   APPEARANCE"),Gold,X+22*S,Y+17*S,nullptr,1.35f*S);
    PreviewX=X+20*S; PreviewY=Y+60*S; PreviewW=420*S; PreviewH=525*S;
    if(auto* Image=Character.GetPreviewTexture())
        DrawTexture(Image,PreviewX,PreviewY,PreviewW,PreviewH,0,0,1,1,FLinearColor::White);
    StyleX=X+460*S;StyleY=Y+60*S;StyleW=424*S;StyleH=525.f*S/float(SurvivalAvatar::Count);
    const auto& A=Character.AvatarStyle();
    for(int32 I=0;I<SurvivalAvatar::Count;++I) {
        const float Top=StyleY+I*StyleH;
        const int32 N=A.Value[I];
        FString Choice=FString::Printf(TEXT("%d / %d"),N+1,SurvivalAvatar::Options[I]);
        if(I>=SurvivalAvatar::Proportion) Choice=FString::Printf(TEXT("%+d"),N-4);
        if(I==SurvivalAvatar::Body) Choice=N?TEXT("Man"):TEXT("Woman");
        if(I==SurvivalAvatar::Height) Choice=FString::Printf(TEXT("%d cm"),A.Cm());
        if(I==SurvivalAvatar::Beard) Choice=N?TEXT("On"):TEXT("Off");
        if(I==SurvivalAvatar::Hair) {
            const TCHAR* Cuts[]={TEXT("Bald"),TEXT("Short"),TEXT("Bun"),TEXT("Long")};
            Choice=Cuts[N];
        }
        DrawRect(Character.AvatarRow()==I?FLinearColor(.3f,.18f,.066f):FLinearColor(.075f,.058f,.044f),StyleX,Top,StyleW,StyleH-2*S);
        DrawText(TEXT("<"),Gold,StyleX+10*S,Top+4*S,nullptr,1.12f*S);
        DrawText(UTF8_TO_TCHAR(SurvivalAvatar::Labels[I]),FLinearColor::White,StyleX+40*S,Top+4*S,nullptr,1.08f*S);
        DrawText(Choice,Gold,StyleX+275*S,Top+4*S,nullptr,1.08f*S);
        DrawText(TEXT(">"),Gold,StyleX+399*S,Top+4*S,nullptr,1.12f*S);
    }
    if(Character.IsCreatingPlayer() && Character.Inventory && Character.Inventory->NoticeFresh())
        DrawText(Character.Inventory->GetNotice(),Gold,X+22*S,Y+628*S,nullptr,.82f*S);
    if(Character.IsCreatingPlayer()) DrawText(TEXT("F2 Settlement    F5 Save in world"),Gold,X+470*S,Y+18*S,nullptr,.94f*S);
    DrawText(TEXT("V  Rotate     Z  Face / body"),Gold,X+22*S,Y+600*S,nullptr,1.05f*S);
    DrawText(Character.IsCreatingPlayer()?TEXT("ENTER New    F6 Load    Home Import"):TEXT("Arrows  Adjust     P  Save     Tab  Cancel"),Gold,StyleX,Y+600*S,nullptr,1.02f*S);
}

/** Text stays readable against both the sky and a dark monster silhouette. */
void ASurvivalHUD::DrawDuelPoint(const FString& Label,FLinearColor Tint,float X,float Y,float Alpha)
{
    float W=0,H=0;
    GetTextSize(Label,W,H,nullptr,1.45f);
    const float Left=X-W*.5f;
    DrawRect(FLinearColor(.012f,.008f,.006f,.8f*Alpha),Left-7,Y-3,W+14,H+6);
    Tint.A=Alpha;
    DrawText(Label,Tint,Left,Y,nullptr,1.45f);
}

/** Keep the center free for aiming. Hostile and friendly events use separate lanes. */
void ASurvivalHUD::DrawDuel(const ASurvivalCharacter& Hero)
{
    const float Mid=Canvas->SizeX*.5f,Top=Canvas->SizeY*.215f;
    const float Width=FMath::Min(356.f,Canvas->SizeX*.68f),Left=Mid-Width*.5f;
    const FLinearColor Gold(.98f,.7f,.32f),Paper(1.f,.92f,.74f),Dark(.018f,.012f,.009f,.93f);
    const FString State=Hero.DuelLabel();
    if(const auto* Target=Hero.DuelTarget.Get()){
        const auto& Brain=Target->Brain;
        const int32 Maximum=Brain.profile().HP;
        const float Fraction=FMath::Clamp(Brain.Health/Maximum,0.f,1.f);
        DrawRect(Dark,Left,Top,Width,42);
        const FString HP=FString::Printf(TEXT("%s   %d / %d HP"),Target->EncounterName(),FMath::CeilToInt(Brain.Health),Maximum);
        DrawText(HP,Paper,Left+10,Top+5,nullptr,1.08f);
        float W=0,H=0;
        GetTextSize(State,W,H,nullptr,1.f);
        if(Hero.WildGroup.count>1){
            DrawRect(Dark,Left,Top+42,Width,26);
            const bool Alert=State.StartsWith(TEXT("ATAK"));
            DrawText(State,Alert?FLinearColor(1.f,.29f,.08f):Gold,Left+10,Top+46);
        }else DrawText(State,Brain.Telegraph?FLinearColor(1.f,.29f,.08f):Gold,Left+Width-W-10,Top+6);
        DrawRect(FLinearColor(.14f,.035f,.023f),Left+10,Top+27,Width-20,8);
        DrawRect(FLinearColor(.82f,.054f,.032f),Left+10,Top+27,(Width-20)*Fraction,8);
        DrawRect(FLinearColor(1.f,.32f,.11f),Left+10,Top+27,(Width-20)*Fraction,2);
    }else if(!State.IsEmpty()){
        DrawRect(Dark,Left,Top,Width,30);
        DrawText(State,Gold,Left+10,Top+6,nullptr,1.1f);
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
        const float Offset=Canvas->SizeX*.13f;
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
