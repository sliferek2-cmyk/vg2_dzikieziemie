#pragma once
#include "SurvivalHero.h"

/** Projection shared by the purchase guard, inspection controls and HUD. */
namespace DzTree {
/** Return the number of purchased nodes in the selected chapter. */
inline int Grade(const DzHero::Progress& P,int I,int PageIndex){
    return PageIndex==2?P.Field[I]:(PageIndex?P.Attributes[I]:P.Talents[I]);
}
/** Clamp a finished branch to its last icon. */
inline int Next(const DzHero::Progress& P,int I,int Traits){
    const int N=Grade(P,I,Traits);
    return N>4?4:N;
}
/** Inspecting another tier cannot accidentally purchase the currently offered tier. */
inline bool Current(const DzHero::Progress& P,int I,int Traits,int Preview){
    return Preview<0 || Preview==Next(P,I,Traits);
}
/** Keep learned nodes visible after a reload. */
inline int Owned(const DzHero::Progress& P,int I,int Traits,const SurvivalStory::Model&){
    return Grade(P,I,Traits);
}
/** Mirror server gates for hover and purchase. */
inline bool Available(const DzHero::Progress& P,int I,int Traits,const SurvivalStory::Model& Story){
    if(!DzHero::Discovered(Traits?int(DzHero::Wood):I,Story)) return false;
    if(Traits==2)return P.Field[I]<5 && P.Budget(I)>0;
    if(!Traits) return P.Eligible(I);
    return P.AttributePoints()>0 && P.Required(I)>0 && P.Level()>=P.Required(I);
}
struct Point {float X,Y;};
constexpr Point Nodes[4][5]={
    {{133,679},{133,575},{133,471},{133,367},{133,263}},
    {{363,679},{363,575},{363,471},{363,367},{363,263}},
    {{737,679},{737,575},{737,471},{737,367},{737,263}},
    {{967,679},{967,575},{967,471},{967,367},{967,263}}
};
/** Targets zero through nineteen identify individual upgrades. */
enum PointerTarget : int { Outside=-1, PageButton=20, CloseButton=21, SpendButton=22 };
/** Invert exactly the HUD's letterboxed 1600x900 transform. */
inline Point ToBoard(float X,float Y,int Width,int Height){
    if(Width<=0 || Height<=0 || X<0 || Y<0 || X>=Width || Y>=Height)return {-1,-1};
    const float S=Width/1600.f<Height/900.f?Width/1600.f:Height/900.f;
    return {(X-Width*.5f)/S+800.f,(Y-Height*.5f)/S+450.f};
}
/** Hit-test in design pixels. Ignore black bars, connector strokes and non-interactive labels. */
inline int Hit(Point At){
    if(At.Y>=833 && At.Y<885){
        if(At.X>=613 && At.X<832)return PageButton;
        if(At.X>=851 && At.X<1064)return CloseButton;
    }
    if(At.X>=1108 && At.X<1522 && At.Y>=705 && At.Y<758)return SpendButton;
    for(int I=0;I<4;I++)for(int J=0;J<5;J++){
        const float Dx=At.X-Nodes[I][J].X,Dy=At.Y-Nodes[I][J].Y;
        if(Dx*Dx+Dy*Dy<=46.f*46.f)return I*5+J;
    }
    return Outside;
}
/** Click the offered step only. A second press on the old socket cannot buy the next one. */
inline bool CanClick(const DzHero::Progress& P,const SurvivalStory::Model& Story,int Row,int Traits,int Preview){
    return Row>=0 && Row<4 && Current(P,Row,Traits,Preview) && Available(P,Row,Traits,Story);
}
}
