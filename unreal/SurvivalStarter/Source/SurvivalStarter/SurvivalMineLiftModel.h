#pragma once
#include <algorithm>
#include <cmath>

namespace DzMineLift {
/** Two-floor state machine; positions are cm relative to lower finished floor. */
enum class Phase { Docked, Closing, Moving };
struct State {
    static constexpr double DefaultTravel=3000.0, Speed=150.0, CloseSeconds=0.6;
    double Travel=DefaultTravel;
    /** Configure only at rest at bottom before any movement. */
    bool Configure(double height) {
        if(Mode!=Phase::Docked||Pos!=0||Goal!=0||(height!=DefaultTravel&&height!=6000.))return false;
        Travel=height;return true;
    }
    double Pos=0, Goal=0, ClosingTime=0;
    Phase Mode=Phase::Docked;
    /** Are doors allowed to open at the lower floor? */
    bool BottomOpen() const { return Mode==Phase::Docked && Pos==0; }
    /** Are doors allowed to open at the upper floor? */
    bool TopOpen() const { return Mode==Phase::Docked && Pos==Travel; }
    /** Reject duplicate or mid-trip requests; no queued surprise movement. */
    bool Request(bool top) {
        const double goal=top?Travel:0;
        if(Mode!=Phase::Docked || goal==Pos) return false;
        Goal=goal; ClosingTime=0; Mode=Phase::Closing; return true;
    }
    /** Doors must be clear continuously during the closing delay. */
    double Advance(double dt,bool clear) {
        if(!std::isfinite(dt)||dt<=0) return Pos;
        if(Mode==Phase::Closing) {
            if(!clear){ClosingTime=0; return Pos;}
            ClosingTime+=dt;
            if(ClosingTime+1e-9<CloseSeconds)return Pos;
            dt=std::max(0.0,ClosingTime-CloseSeconds);Mode=Phase::Moving;
        }
        if(Mode!=Phase::Moving || !clear) return Pos;
        const double step=std::min(std::abs(Goal-Pos),Speed*dt);
        return Pos+std::copysign(step,Goal-Pos);
    }
    /** Commit only the actual swept movement; blocked motion never opens a remote gate. */
    bool Confirm(double reached) {
        if(Mode!=Phase::Moving||!std::isfinite(reached))return false;
        if(reached<std::min(Pos,Goal)-.01 || reached>std::max(Pos,Goal)+.01)return false;
        Pos=std::clamp(reached,std::min(Pos,Goal),std::max(Pos,Goal));
        if(std::abs(Goal-Pos)<.05){Pos=Goal;Mode=Phase::Docked;}
        return true;
    }
};
}
