#pragma once
#include <algorithm>
#include <cmath>

namespace SurvivalJoints {
    /** Game tuning in degrees, relative to bind pose except absolute hinge flexion. */
    struct Limit {
        double MinFlex, MaxFlex, Side, Twist, Soft, Preferred;
        bool Hinge;
    };
    enum class Joint { Hip, Knee, Ankle, Shoulder, Elbow, Wrist, Spine, Neck, Pelvis };
    /** Per-joint R1 presets. Positive hip and shoulder motion is forward. */
    inline constexpr Limit Human[] = {
        {-32,118,48,38,7,0,false}, {0,142,0,0,5,8,true}, {-42,50,24,22,5,0,false},
        {-65,155,105,78,10,0,false}, {0,145,0,72,6,12,true}, {-65,65,35,25,6,0,false},
        {-24,35,23,30,4,0,false}, {-42,48,38,65,6,0,false}, {-26,32,22,28,4,0,false}
    };
    /** Alternative chain presets for future rigs. Bind axes and dimensions per species. */
    struct Profile { Limit Root, Middle, End; };
    inline constexpr Profile Humanoid{Human[0],Human[1],Human[2]};
    inline constexpr Profile Quadruped{{-60,90,35,25,6,0,false},{0,135,0,0,5,20,true},Human[2]};
    inline constexpr Profile Digitigrade{Quadruped.Root,Quadruped.Middle,{-65,55,18,14,5,0,false}};
    inline constexpr Profile Arachnid{{-80,80,85,40,7,0,false},{0,155,0,0,6,45,true},Digitigrade.End};
    using CustomMonster = Profile;

    /** Local Cartesian components for the engine and offline adapters. */
    struct Vec { double X,Y,Z; };
    struct Quat { double W,X,Y,Z; };
    inline constexpr double Deg=57.29577951308232;
    /** Ease into a hard endpoint with continuous slope. Invalid requests rest. */
    inline double Bound(double Value,double Low,double High,double Soft,double Rest=0.) {
        if (!std::isfinite(Value)) Value=Rest;
        const double Width=std::clamp(Soft,0.,(High-Low)*.5);
        const double V=std::clamp(Value,Low,High);
        const double Dist=std::min(V-Low,High-V);
        if (Dist>=Width) return V;
        const double U=Dist/Width;
        const double Eased=Width*U*U*(2.-U);
        return V-Low<High-V ? Low+Eased : High-Eased;
    }
    /** Project flexion and lateral swing onto an elliptical cone. */
    inline Vec Angles(const Limit& L,Vec A) {
        const double T=Bound(A.Z,-L.Twist,L.Twist,L.Soft);
        if (L.Hinge) return {Bound(A.X,L.MinFlex,L.MaxFlex,L.Soft,L.Preferred),0.,T};
        if (!std::isfinite(A.X+A.Y)) return {L.Preferred,0.,T};
        const double Radius=A.X<0.?-L.MinFlex:L.MaxFlex;
        const double R=std::hypot(A.X/Radius,A.Y/L.Side);
        if (R<1.e-10) return {0.,0.,T};
        const double Scale=Bound(R,0.,1.,L.Soft/std::min(Radius,L.Side))/R;
        // The cone centre is not an endpoint: keep the central response linear.
        const double K=R<=.5?1.:Scale;
        return {K*A.X,K*A.Y,T};
    }
    /** Hamilton product of two local rotations. */
    inline Quat Product(Quat A,Quat B) {
        return {A.W*B.W-A.X*B.X-A.Y*B.Y-A.Z*B.Z,
                A.W*B.X+A.X*B.W+A.Y*B.Z-A.Z*B.Y,
                A.W*B.Y-A.X*B.Z+A.Y*B.W+A.Z*B.X,
                A.W*B.Z+A.X*B.Y-A.Y*B.X+A.Z*B.W};
    }
    /** Convert a rotation vector in degrees to a unit quaternion. */
    inline Quat Rotation(Vec V) {
        const double D=std::hypot(V.X,V.Y,V.Z);
        if (D<1.e-10) return {1,0,0,0};
        const double K=std::sin(D/(2.*Deg))/D;
        return {std::cos(D/(2.*Deg)),K*V.X,K*V.Y,K*V.Z};
    }
    /** Decompose unit bind-relative rotation in a right-handed flex/side/shaft frame. */
    inline Vec Decode(Quat Q,double BindFlex) {
        if (Q.W<0.) Q={-Q.W,-Q.X,-Q.Y,-Q.Z};
        const double N=std::hypot(Q.W,Q.Z);
        const Quat Twist=N<1.e-10?Quat{1,0,0,0}:Quat{Q.W/N,0,0,Q.Z/N};
        const Quat Swing=Product(Q,{Twist.W,0,0,-Twist.Z});
        const double D=std::hypot(Swing.X,Swing.Y);
        const double K=D<1.e-10?0.:2.*Deg*std::atan2(D,Swing.W)/D;
        return {BindFlex+K*Swing.X,K*Swing.Y,2.*Deg*std::atan2(Twist.Z,Twist.W)};
    }
    /** Project the requested pose, restoring the measured neutral hinge angle. */
    inline Quat Constrain(const Limit& L,Quat Q,double BindFlex) {
        const Vec A=Angles(L,Decode(Q,BindFlex));
        return Product(Rotation({A.X-BindFlex,A.Y,0}),Rotation({0,0,A.Z}));
    }
    /** Ordered compensation in centimetres. Step is a request for the movement controller. */
    struct ReachPlan { double Shoulder, Spine, Hip, Step; };
    /** Distribute excess forward reach without lengthening any limb. */
    inline ReachPlan Plan(double Distance,double Arm) {
        const double Extra=std::max(0.,Distance-Arm);
        return {std::min(Extra,4.),std::clamp(Extra-4.,0.,10.),
                std::clamp(Extra-14.,0.,7.),std::max(0.,Extra-21.)};
    }
}
