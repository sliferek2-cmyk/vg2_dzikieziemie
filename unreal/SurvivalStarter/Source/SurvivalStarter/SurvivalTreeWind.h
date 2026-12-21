#pragma once
#include "SurvivalSceneryModel.h"

namespace DzTreeWind
{
    /** Custom primitive data shared by every material slot, including the riding masks. */
    enum Slot { Strength=0, DetailRadius=1, TipX=2, TipY=3, TipZ=4 };

    /** Peak tip displacement as a fraction of the flexible length. */
    inline float Gust(SurvivalScenery::Effect Weather)
    {
        using SurvivalScenery::Effect;
        switch(Weather) {
            case Effect::Wind: return .105f;
            case Effect::Rain: return .075f;
            case Effect::Snow: return .045f;
            default: return .028f;
        }
    }

    /** Foliage quality 0 keeps only cheap sway. Distances are in UE centimetres. */
    inline float Radius(int Quality)
    {
        return Quality<=0?0.f:Quality==1?5000.f:Quality==2?10000.f:15000.f;
    }
}
