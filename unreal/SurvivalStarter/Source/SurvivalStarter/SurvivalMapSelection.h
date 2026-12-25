#pragma once
#include "SurvivalValleyModel.h"

namespace DzFieldUI {
/** Local map navigation. A preview never changes the destination or the resource search. */
struct MapSelection {
    int Pin=-1, Focus=-1;
    float LastX=-1.f, LastY=-1.f;

    /** Match the HUD grid, with north at row zero and east on the right. */
    static int Sector(double North,double East){
        return (9-DzValley::Index(North))*10+DzValley::Index(East);
    }
    /** Exclude legend and close controls from sector actions. */
    static bool Cell(int Id){return Id>=0 && Id<100;}
    /** Keep keyboard focus while the physical mouse rests over another control. */
    void Pointer(float X,float Y){
        if(std::abs(X-LastX)>.5f || std::abs(Y-LastY)>.5f){
            Focus=-1;
            LastX=X; LastY=Y;
        }
    }
    /** A keyboard selection has priority over a stationary pointer. */
    int Preview(int Hover) const {return Cell(Focus)?Focus:Hover;}
    /** Move at most one row and column. Edges stop movement instead of wrapping. */
    void Step(int Hover,int Here,int Dx,int Dy){
        const int Visible=Preview(Hover);
        const int Start=Cell(Visible)?Visible:Cell(Pin)?Pin:Here;
        if(!Cell(Start))return;
        const int Row=std::clamp(Start/10+std::clamp(Dy,-1,1),0,9);
        const int Col=std::clamp(Start%10+std::clamp(Dx,-1,1),0,9);
        Focus=Row*10+Col;
    }
    /** Confirm either a clicked sector or the highlighted keyboard selection. */
    void Toggle(int Id){
        if(Cell(Id))Pin=Pin==Id?-1:Id;
    }
};
}
