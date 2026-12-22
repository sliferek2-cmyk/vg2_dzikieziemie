#pragma once
#include <algorithm>
#include <cmath>

namespace SurvivalLegIK {
    /** Distances in mesh centimetres along and perpendicular to the hip-target ray. */
    struct Solution { double Reach, Along, Bend; };

    /** Clamp to the reachable annulus and solve the knee triangle by cosine law. */
    inline Solution Solve(double Upper, double Lower, double Distance) {
        if (!(Upper > .01 && Lower > .01 && Distance >= 0.) ||
            !std::isfinite(Upper + Lower + Distance)) return {};
        const double Reach = std::clamp(Distance, std::abs(Upper-Lower)+.001, Upper+Lower-.001);
        const double Along = (Upper*Upper-Lower*Lower+Reach*Reach)/(2.*Reach);
        return {Reach, Along, std::sqrt(std::max(0., Upper*Upper-Along*Along))};
    }

    /** Signed travel and clearance of one ankle, relative to its resting position. */
    struct Step { double Offset, Lift; };

    /** Advance by measured horizontal distance, keeping phase continuous across speed changes. */
    inline double Advance(double Phase, double Travel, double HalfSpan) {
        if (!(HalfSpan > 0. && Travel >= 0.) || Travel > 4.*HalfSpan) return 0.;
        return std::fmod(Phase + Travel/(4.*HalfSpan), 1.);
    }

    /** Stance cancels root travel. Swing matches stance velocity at both contacts. */
    inline Step Sample(double Phase, bool Right, double HalfSpan, double Height) {
        const double T = 2.*std::fmod(Phase + (Right ? .5 : 0.), 1.);
        if (T <= 1.) return {HalfSpan*(1.-2.*T), 0.};
        const double U = T-1.;
        return {HalfSpan*(-1.-2.*U+4.*U*U*(3.-2.*U)), Height*16.*U*U*(1.-U)*(1.-U)};
    }

    /** Chest angles in radians and forward components of the R1 arm directions. */
    struct UpperPose {
        double Lean, Twist, LeftArm, RightArm, LeftForearm, RightForearm;
    };

    /** Convert the left ankle's signed centimetres to the Blender preview's metre scale.
        Backwards motion reverses the swing. Strafe reduces it to the forward projection. */
    inline UpperPose CounterSwing(double Offset, double Forward, double Lean, double Elbow) {
        const double X = Offset * std::clamp(Forward, -1., 1.) * .01;
        const double Swing = 2.35 * X;
        return {Lean, -.25*X, -Swing, Swing, Elbow-Swing, Elbow+Swing};
    }
}
