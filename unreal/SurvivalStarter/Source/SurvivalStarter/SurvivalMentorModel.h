#pragma once
#include "SurvivalAvatarModel.h"

namespace SurvivalMentor {
    /** The guide uses the same fitted garments and colour swatches as the creator. */
    inline SurvivalAvatar::Profile Appearance()
    {
        using namespace SurvivalAvatar;
        Profile Look;
        Look.Set(Body,1);
        Look.Set(Height,6);
        Look.Set(Build,6);
        Look.Set(Shoulders,6);
        Look.Set(Jaw,6);
        Look.Set(Hair,1);
        Look.Set(Dye,5);
        Look.Set(Beard,1);
        Look.Set(Tunic,0);
        Look.Set(Leather,1);
        Look.Worn[1]=Look.Worn[2]=Look.Worn[3]=true;
        return Look;
    }

    /** Relax both arms around the fitted 179 cm guide's shoulders before computing normals.
        Blend into the sleeve seam. Leave hips, face and the central tunic unchanged. */
    inline SurvivalAvatar::Point RestPose(SurvivalAvatar::Point P)
    {
        const double Side=std::abs(P.Y);
        if(Side<=18.5 || P.Z<91.) return P;
        const double W=std::clamp((Side-18.5)/11.,0.,1.);
        const double Ease=W*W*(3.-2.*W);
        const double Pitch=.332*Ease,Roll=.428*Ease;
        const double X=P.X-2.,Y=Side-21.,Z=P.Z-142.;
        const double Back=Z*std::cos(Pitch)-X*std::sin(Pitch);
        return {2.+X*std::cos(Pitch)+Z*std::sin(Pitch),
                std::copysign(21.+Y*std::cos(Roll)+Back*std::sin(Roll),P.Y),
                142.+Back*std::cos(Roll)-Y*std::sin(Roll)};
    }

    /** Shortest turn in degrees, without snapping around after a long frame. */
    inline double Turn(double Current,double Target,double Seconds)
    {
        const double Limit=130.*std::clamp(Seconds,0.,.1);
        return Current+std::clamp(std::remainder(Target-Current,360.),-Limit,Limit);
    }
}
