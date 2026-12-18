#pragma once
#include "SurvivalInventoryModel.h"
#include <cmath>

namespace DzWorld {struct Town;}
namespace SurvivalFire {
enum class Weather { Clear, Rain, Snow, Wind };
struct Climate { Weather Sky=Weather::Clear; bool Sheltered=false, Frozen=false, Night=false; };
enum class Ignition { Ready, Burning, Empty, Wet, Wind };

/** Portable campfire simulation matching fire.js. Time is active gameplay seconds. */
class Campfire {
    friend struct DzWorld::Town;
    int Stock=0;
    double Wetness=0, Heat=0, Remaining=0;
    bool Cooking=false;
    double Progress=0;

    /** Consume one dry log only when the previous one is exhausted. */
    bool StartLog() {
        if(!Stock || Wetness>15) return false;
        if(--Stock==0) Wetness=0;
        Remaining=120;
        return true;
    }
public:
    /** Snapshot of fire and production state for UI and parity tests. */
    struct State {int Logs; double Moisture,Temperature,Seconds; bool HasEgg; double Cooked;};
    /** Read a copy without granting mutation rights. */
    State Read() const {return {Stock,Wetness,Heat,Remaining,Cooking,Progress};}
    /** Prevent demolition while paid resources remain. */
    bool Occupied() const {return Stock || Remaining>0 || Cooking;}
    /** Charge exactly one wood from the backpack, mixing moisture by weight. */
    bool Feed(SurvivalInventory::Model& Pack,Climate C) {
        if(Stock>=8 || !Pack.RemoveType(SurvivalInventory::Item::Wood,1)) return false;
        const double Water=C.Sheltered?0:C.Sky==Weather::Rain?80:C.Sky==Weather::Snow?35:0;
        Wetness=(Wetness*Stock+Water)/(Stock+1);
        ++Stock;
        return true;
    }
    /** Explain rejected ignition without using another log. */
    Ignition Light(Climate C) {
        if(Remaining>0) return Ignition::Burning;
        if(!Stock) return Ignition::Empty;
        if(Wetness>15) return Ignition::Wet;
        if(!C.Sheltered && C.Sky==Weather::Wind) return Ignition::Wind;
        if(!StartLog()) return Ignition::Empty;
        Heat=100;
        return Ignition::Ready;
    }
    /** Discard only the active flame, retaining stock and cooking progress. */
    void Extinguish() {Heat=Remaining=0;}
    /** Apply exposure independently from the burn clock, as in the original. */
    void Exposure(Climate C,double Dt) {
        if(!std::isfinite(Dt) || Dt<=0) return;
        const auto Sky=C.Sheltered?Weather::Clear:C.Sky;
        const double Dry=C.Frozen?.2:C.Sheltered?2.5:Sky==Weather::Wind?3.5:C.Night?.4:1.6;
        const double Rate=Sky==Weather::Rain?4:Sky==Weather::Snow?1.2:-Dry;
        Wetness=Stock?std::clamp(Wetness+Rate*Dt,0.,100.):0;
        if(Remaining<=0) return;
        const double Change=Sky==Weather::Rain?-4:Sky==Weather::Snow?-1:Sky==Weather::Wind?-.8:8;
        Heat=std::clamp(Heat+Change*Dt,0.,100.);
        if(Heat<=0) Extinguish();
    }
    /** Advance over multiple logs and pause cooking below the heat threshold. */
    void Burn(Climate C,double Dt) {
        if(!std::isfinite(Dt) || Dt<=0) return;
        const double Rate=!C.Sheltered && C.Sky==Weather::Wind?1.25:1;
        while(Dt>1.e-8 && Remaining>0) {
            const double Span=std::min(Dt,Remaining/Rate);
            if(Heat>=30 && Cooking) Progress=std::min(20.,Progress+Span);
            Remaining=std::max(0.,Remaining-Span*Rate);
            Dt-=Span;
            if(Remaining<=1.e-8 && !StartLog()) Extinguish();
        }
    }
    /** Reserve a single egg from the caller's stock pending a future farming adapter. */
    bool Roast(int& Eggs) {
        if(Cooking || Eggs<=0) return false;
        --Eggs; Cooking=true; Progress=0; return true;
    }
    /** Deliver both food portions atomically, retaining output when the pack is full. */
    bool Collect(SurvivalInventory::Model& Pack) {
        if(!Cooking || Progress<20) return false;
        auto Candidate=Pack;
        if(Candidate.Add(SurvivalInventory::Item::Food,2)!=2) return false;
        Pack=Candidate; Cooking=false; Progress=0; return true;
    }
};
}
