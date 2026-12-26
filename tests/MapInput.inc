/** Lightweight controller for the production NavigateMap method. No renderer. */
#include "SurvivalFieldUI.h"
#include "SurvivalMapSelection.h"
#include <cassert>
#include <cstdio>
using int32=int;
namespace EKeys { enum Key {Left,Right,Up,Down,Enter,Delete,LeftAlt,RightAlt,Idle}; }
using FKey=EKeys::Key;
struct APlayerController {
    FKey Key=EKeys::Idle;
    bool Alt=false;
    /** Return a fixed test viewport. */
    void GetViewportSize(int& W,int& H)const{W=1600;H=900;}
    /** Simulate a single key edge. */
    bool WasInputKeyJustPressed(FKey K)const{return K==Key;}
    /** Simulate the fullscreen modifier. */
    bool IsInputKeyDown(FKey K)const{return K==EKeys::LeftAlt && Alt;}
};
template<class T> T* Cast(APlayerController* PC){return PC;}
struct Point {
    double X=0,Y=0;
    /** Offset from the centre of the valley. */
    Point operator-(Point Other)const{return {X-Other.X,Y-Other.Y};}
};
struct ASurvivalCharacter {
    struct Land {
        Point ValleyOrigin;
        bool On=true;
        bool IsValid()const{return On;}
        Land* operator->(){return this;}
    } Valley;
    struct Bars {
        float Health=100;
        Bars GetVitals()const{return *this;}
    } Stats,*Vitals=&Stats;
    APlayerController PC,*Controller=&PC;
    DzFieldUI::MapSelection MapChoice;
    float MX=1030,MY=465;
    bool Mouse=true;
    /** Return the same simulated pointer used by the HUD. */
    bool PointerXY(float& X,float& Y)const{X=MX;Y=MY;return Mouse;}
    Point GetActorLocation()const{return {0,0};}
    void NavigateMap();
    /** Call the production input handler once per press. */
    void Press(FKey Key){PC.Key=Key;NavigateMap();}
};
/** Cover focus transfer, absent controller, stationary cursor, life state and Alt+Enter. */
int main(){
    ASurvivalCharacter C;
    auto& M=C.MapChoice;
    const int Click=DzFieldUI::MapSelection::Point(231,187);
    M.Toggle(Click);
    C.Press(EKeys::Right);
    assert(M.Focus==Click+10 && M.Pin==Click);
    C.Press(EKeys::Enter);
    assert(M.Pin==Click+10);
    C.PC.Alt=true;C.Press(EKeys::Enter);assert(M.Pin==Click+10);
    C.PC.Alt=false;
    C.MX=610;C.MY=345;C.Press(EKeys::Idle);assert(M.Focus==-1);
    C.Press(EKeys::Enter);assert(M.Pin==Click);
    C.Press(EKeys::Enter);assert(M.Pin==-1);
    const int North=DzFieldUI::MapSelection::Point(260,250);
    C.Mouse=false;C.Press(EKeys::Up);C.Press(EKeys::Enter);
    assert(M.Focus==North && M.Pin==North);
    C.Stats.Health=0;C.Press(EKeys::Delete);assert(M.Pin==North);
    C.Stats.Health=100;C.Valley.On=false;C.Press(EKeys::Delete);assert(M.Pin==North);
    C.Valley.On=true;C.Controller=nullptr;C.Press(EKeys::Delete);assert(M.Pin==North);
    C.Controller=&C.PC;C.Press(EKeys::Delete);assert(M.Pin==-1);
    puts("PASS: real map input method with simulated controller");
}
