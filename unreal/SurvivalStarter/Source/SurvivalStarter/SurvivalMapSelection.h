#pragma once
#include "SurvivalValleyModel.h"

namespace DzFieldUI {
/** Local map navigation. A preview never changes the destination or the resource search. */
struct MapSelection {
    int Pin=-1, Focus=-1;
    float LastX=-1.f, LastY=-1.f;

    // A pin addresses an individual pixel of the 520-unit board. Menu codes stay separate.
    static int Point(int x,int y){return 1000+std::clamp(x,0,519)+520*std::clamp(y,0,519);}
    static int X(int id){return (id-1000)%520;}
    static int Y(int id){return (id-1000)/520;}
    static int World(double north,double east){
        return Point(int(std::round(260.+east*.0052)),int(std::round(260.-north*.0052)));
    }
    static double North(int id){return (260-Y(id))/.0052;}
    static double East(int id){return (X(id)-260)/.0052;}
    static bool Cell(int id){return id>=1000 && id<1000+520*520;}
    /** Keep keyboard focus while the physical mouse rests over another control. */
    void Pointer(float X,float Y){
        if(std::abs(X-LastX)>.5f || std::abs(Y-LastY)>.5f){
            Focus=-1;
            LastX=X; LastY=Y;
        }
    }
    /** A keyboard selection has priority over a stationary pointer. */
    int Preview(int Hover) const {return Cell(Focus)?Focus:Hover;}
    /** Move by ten screen units. Edges stop movement instead of wrapping. */
    void Step(int Hover,int Here,int Dx,int Dy){
        const int Visible=Preview(Hover);
        const int Start=Cell(Visible)?Visible:Cell(Pin)?Pin:Here;
        if(!Cell(Start))return;
        Focus=Point(X(Start)+10*Dx,Y(Start)+10*Dy);
    }
    /** Confirm either a clicked point or the highlighted keyboard selection. */
    void Toggle(int Id){
        if(Cell(Id))Pin=Pin==Id?-1:Id;
    }
};
}
