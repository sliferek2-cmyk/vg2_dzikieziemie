#include "SurvivalJointLimits.h"
#include <cassert>
#include <iostream>

using namespace SurvivalJoints;

/** Test the soft band, saturation, preferred fallback and hinge plane. */
static void CheckBounds() {
    assert(Bound(90.,0.,145.,6.)==90.);
    assert(Bound(143.,0.,145.,6.)>143.);
    assert(Bound(146.,0.,145.,6.)==145.);
    assert(Bound(-20.,0.,145.,6.)==0.);
    assert(Bound(NAN,0.,145.,6.,12.)==12.);
    assert(Bound(4.,0.,0.,0.)==0.);
    const auto Knee=Angles(Human[1],{180.,45.,25.});
    assert(Knee.X==142. && Knee.Y==0. && Knee.Z==0.);
    const auto Hip=Angles(Human[0],{0.,0.,85.});
    assert(Hip.Z==38.);
    const auto Planar=Angles(Human[4],{-20.,40.,110.});
    assert(Planar.X==0. && Planar.Y==0. && Planar.Z==72.);
}

/** Recover a nonzero bind angle, handle equivalent signs and a pure half turn. */
static void CheckRotations() {
    const auto Q=Product(Rotation({30.,0.,0.}),Rotation({0.,0.,40.}));
    for (double S : {-1.,1.}) {
        const auto V=Decode({S*Q.W,S*Q.X,S*Q.Y,S*Q.Z},42.);
        assert(std::abs(V.X-72.)<1e-8 && std::abs(V.Y)<1e-8 && std::abs(V.Z-40.)<1e-8);
    }
    assert(std::abs(Decode({0.,1.,0.,0.},0.).X-180.)<1e-8);
    assert(Rotation({0.,0.,0.}).W==1.);
}

/** Drive a full swing and twist grid through both conversion stages and check the final pose. */
static void CheckJoint(const Limit& L) {
    const double Rest=L.Hinge?43.:0.;
    for (int F=-150; F<=150; F+=10) for (int S=-75;S<=75;S+=15)
        for (int T=-170;T<=170;T+=10) {
            const auto Input=Product(Rotation({double(F),double(S),0.}),Rotation({0.,0.,double(T)}));
            const auto Q=Constrain(L,Input,Rest);
            assert(std::abs(Q.W*Q.W+Q.X*Q.X+Q.Y*Q.Y+Q.Z*Q.Z-1.)<1e-9);
            const auto A=Decode(Q,Rest);
            assert(A.X>=L.MinFlex-1e-7 && A.X<=L.MaxFlex+1e-7 && std::abs(A.Z)<=L.Twist+1e-7);
            if (L.Hinge) assert(std::abs(A.Y)<1e-7);
            else assert(std::hypot(A.X/(A.X<0.?-L.MinFlex:L.MaxFlex),A.Y/L.Side)<=1.+1e-7);
        }
}

/** Check ordered compensation without an unsolicited movement command. */
static void CheckReach() {
    assert(Plan(50.,60.).Shoulder==0.);
    assert(Plan(63.,60.).Spine==0.);
    assert(Plan(69.,60.).Hip==0.);
    assert(Plan(79.,60.).Step==0.);
    const auto P=Plan(98.,60.);
    assert(P.Shoulder==4. && P.Spine==10. && P.Hip==7. && P.Step==17.);
}

/** Verify all human joints and example creature chains. */
int main() {
    CheckBounds(); CheckRotations(); CheckReach();
    for (const auto& L:Human) CheckJoint(L);
    const CustomMonster Custom{Arachnid.Root,Quadruped.Middle,Digitigrade.End};
    for (const auto& P:{Humanoid,Quadruped,Digitigrade,Arachnid,Custom}) {
        CheckJoint(P.Root); CheckJoint(P.Middle); CheckJoint(P.End);
    }
    std::cout<<"Joint limits and reach PASS\n";
}
