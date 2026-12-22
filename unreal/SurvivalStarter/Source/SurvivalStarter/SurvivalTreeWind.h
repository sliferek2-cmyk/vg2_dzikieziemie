#pragma once
#include "SurvivalSceneryModel.h"

namespace DzTreeWind
{
    /** Custom primitive data shared by every material slot, including the riding masks. */
    enum Slot { Strength=0, DetailRadius=1, TipX=2, TipY=3, TipZ=4, ContactStart=5 };

    /** Full wind detail in cm, independent of the pine low preset. */
    inline int GrassRadius(int Quality)
    {
        return Quality<=0?2500:Quality==1?5000:Quality==2?10000:15000;
    }

    /** Keep a low-cost wave beyond the detail boundary and a short static margin. */
    inline int GrassCull(int Quality)
    {
        return (Quality>=3?15000:GrassRadius(Quality)*3/2)+500;
    }

    /** Advance four paired contact samples without connecting teleports. */
    template<typename Point>
    inline void AdvanceTrail(Point (&History)[8],const Point& Player,const Point& Other)
    {
        for(int I=7;I>=2;--I) History[I]=History[I-2];
        History[0]=Player;
        History[1]=Other;
    }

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
