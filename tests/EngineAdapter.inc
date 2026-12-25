/** Minimal engine interfaces for headless tests. No rendering, asset loading or UE reflection. */
#include "SurvivalHero.h"
#include "SurvivalTreeChoice.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <iostream>
#include <cmath>
#define TEXT(x) x
#define UE_ARRAY_COUNT(x) (sizeof(x)/sizeof(x[0]))
using TCHAR=char;
constexpr int NM_Standalone=0;
/** Format labels with the same argument types as the production calls. */
struct FString:std::string {
    using std::string::string;
    /** Capture text for assertions. */
    template<class... T> static FString Printf(const char* F,T... Args){
        char B[512]; std::snprintf(B,sizeof B,F,Args...); return B;
    }
};
/** Stub paint colour. */
struct FLinearColor { FLinearColor(float,float,float,float=1){} };
/** Stub screen bounds. */
struct Size {int SizeX=1280,SizeY=720;};
/** Use standard C++ equivalents for scalar math. */
namespace FMath {auto Min=std::fminf;auto Max=std::fmaxf;
inline bool IsFinite(float V){return std::isfinite(V);}
inline float Clamp(float V,float A,float B){return std::clamp(V,A,B);}}
/** Fake clock and invocation flags. */
struct Clock {double GetTimeSeconds(){return 10;}};
struct FCommandLine {static bool Get(){return Arena;} static inline bool Arena=false;};
struct FParse {static bool Param(bool Value,const char*){return Value;}};
struct ASurvivalCharacter;
/** The fixture always uses its concrete owner. */
template<class T> T* Cast(ASurvivalCharacter* P){return P;}
/** Store the same mutable state used by the production adapters. */
struct USurvivalInventoryComponent {
    ASurvivalCharacter* Owner{};
    ASurvivalCharacter* GetOwner(){return Owner;}
    Clock Time;Clock* GetWorld(){return &Time;}
    SurvivalStory::Model Story;
    DzHero::Progress Training;
    FString TrainingMessage;double TrainingUntil=0;
    const auto& GetStory() const{return Story;}
    const auto& HeroStats() const{return Training;}
    void PracticeHero(int,int=1);
};
/** Track notifications emitted by the real vital simulation. */
struct USurvivalVitalsComponent {
    ASurvivalCharacter* Owner{};
    ASurvivalCharacter* GetOwner(){return Owner;}
    float HungerSecondsPerPoint=12,ThirstSecondsPerPoint=8;
    struct Bars{float Hunger=100,Thirst=100,Stamina=100,Health=100;} Vitals;
    Bars GetVitals() const{return Vitals;}
    struct Event{int N=0;void Broadcast(){++N;}} OnVitalsUpdated;
    static float Bounded(float);
    void AdvanceVitals(float,bool);
};
/** Test actor with toggles for blocked inputs. */
struct ASurvivalCharacter {
    bool HeroSheetOpen=false,MenuVisible=false,bStartingStyle=false,bBuildMode=false,bInventoryOpen=false,bJournalOpen=false,LanBound=false;
    int AttributesOpen=0,HeroSelection=0,Mode=0,HeroPreview=-1,TreeHover=-1;
    float TreeX=-1.f,TreeY=-1.f;
    void TreePointer(float,float,bool);
    void SetTreeCursor(bool Open){assert(Open==HeroSheetOpen);}
    USurvivalInventoryComponent* Inventory{};
    USurvivalVitalsComponent* Vitals{};
    int GetNetMode() const{return Mode;}
    bool HasAuthority() const{return Mode!=1;}
    void ServerTrainHero(int,bool,int){assert(false);}
    bool SheetVisible() const;
    void InspectHeroNode();void ToggleAttributes();void ToggleHeroSheet();void PreviousDiscipline();void NextDiscipline();void TrainHero();
};
/** Record every HUD label for the integrated character test. */
struct ASurvivalHUD {
    Size Bounds;Size* Canvas=&Bounds;std::string Labels;
    void DrawRect(FLinearColor,float,float,float,float){}
    void DrawText(const FString& S,FLinearColor,float,float,void*,float){Labels+=S;}
    void DrawAttributeTree(const ASurvivalCharacter&,float,float,float);
    bool DrawSkillAtlas(const ASurvivalCharacter&){return false;}
    void DrawHeroSheet(const ASurvivalCharacter&);
};

/** Exercise menu guards, practice, purchases, HUD hints and sustained hunger. */
int main(){
    ASurvivalCharacter C; USurvivalInventoryComponent I; USurvivalVitalsComponent V;
    C.Inventory=&I; C.Vitals=&V; I.Owner=V.Owner=&C;
    ASurvivalHUD H;
    I.Story.Begin();
    C.ToggleHeroSheet();assert(C.SheetVisible());
    H.DrawHeroSheet(C);assert(H.Labels.find("mentorem")!=std::string::npos);
    C.PreviousDiscipline();assert(C.HeroSelection==3);
    C.NextDiscipline();assert(C.HeroSelection==0);
    I.Story.Talk(SurvivalInventory::Model{});
    FCommandLine::Arena=true; I.PracticeHero(DzHero::Battle);assert(I.Training.Total()==0);
    FCommandLine::Arena=false;
    C.Mode=1;I.PracticeHero(DzHero::Ore);assert(!C.SheetVisible() && I.Training.Total()==0);
    C.Mode=0;I.PracticeHero(DzHero::Wood,5);assert(I.TrainingUntil==13 && I.Training.Free()==1);
    C.bInventoryOpen=true; C.TrainHero();assert(I.Training.Free()==1);
    C.bInventoryOpen=false; H.Labels.clear();H.DrawHeroSheet(C);
    assert(H.Labels.find("END")!=std::string::npos);
    C.InspectHeroNode();assert(C.HeroPreview==1);C.TrainHero();assert(I.Training.Free()==1);
    for(int J=0;J<4;++J){C.InspectHeroNode();} assert(C.HeroPreview==0);
    C.TrainHero();C.TrainHero();assert(I.Training.Bonus(0)==6 && I.Training.Free()==1);
    V.AdvanceVitals(12.f,false);assert(std::abs(V.Vitals.Hunger-99.06f)<.001f);
    assert(V.Vitals.Thirst==98.5f && V.OnVitalsUpdated.N==1);
    for(int A=0;A<4;++A){H.DrawHeroSheet(C);C.NextDiscipline();}
    C.ToggleAttributes();assert(C.AttributesOpen);
    H.Labels.clear();H.DrawHeroSheet(C);assert(H.Labels.find("Inteligencja")!=std::string::npos);
    C.TrainHero();C.NextDiscipline();C.TrainHero();assert(I.Training.AttributePoints()==0);
    for(int A=0;A<4;++A){H.DrawHeroSheet(C);C.NextDiscipline();}
    C.ToggleHeroSheet();assert(!C.SheetVisible());
    C.ToggleHeroSheet();
    I.Training=DzHero::Progress{};
    I.Training.Practice[0]=100;
    C.TreePointer(133,679,false);
    assert(C.TreeHover==0 && C.HeroPreview==0 && I.Training.Talents[0]==0);
    C.TreePointer(133,575,true);
    assert(I.Training.Talents[0]==0);
    C.TreePointer(133,679,true);C.TreePointer(133,679,true);
    assert(I.Training.Talents[0]==1 && C.HeroPreview==0);
    C.TreePointer(1300,740,true);assert(I.Training.Talents[0]==1);
    C.TreePointer(133,575,false);C.TreePointer(1300,740,true);assert(I.Training.Talents[0]==2);
    C.TreePointer(700,860,true);assert(C.AttributesOpen);
    C.TreePointer(133,679,true); C.TreePointer(133,679,true);
    assert(I.Training.Attributes[0]==1);
    C.TreePointer(950,860,true);assert(!C.SheetVisible());
    C.TreePointer(363,679,true);assert(I.Training.Attributes[1]==0);
    std::cout<<"PASS: mouse hover, duplicate clicks, locked nodes, buy button, tabs and dismissal\n";
    std::cout<<"PASS: input, HUD labels, practice, training and vitals (engine adapter)\n";
}
