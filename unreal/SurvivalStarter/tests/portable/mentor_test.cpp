#include "../../Source/SurvivalStarter/SurvivalMentorModel.h"
#include <cassert>
#include <cmath>

int main()
{
    using namespace SurvivalAvatar;
    const auto Guide=SurvivalMentor::Appearance();
    assert(Guide.Value[Body]==1 && Guide.Cm()==179);
    for(int I=0;I<Count;++I) assert(Guide.Value[I]>=0 && Guide.Value[I]<Options[I]);
    assert(Guide.Show(10) && Guide.Show(13) && !Guide.Show(11) && !Guide.Show(12));
    assert(Guide.Fabric(1,0,.7)==1 && Guide.Fabric(2,0,.4)==2 && Guide.Fabric(3,0,.1)==3);
    assert(!Profile().Worn[1]);

    using SurvivalMentor::RestPose;
    const auto Right=RestPose({39,54,99}),Left=RestPose({39,-54,99});
    assert(Right.X==Left.X && Right.Y==-Left.Y && Right.Z==Left.Z);
    assert(Right.X<30 && Right.Y>24 && Right.Y<34 && Right.Z>68 && Right.Z<85);
    assert(RestPose({10,22,80}).Z==80 && RestPose({14,15,130}).Y==15);

    using SurvivalMentor::Turn;
    assert(Turn(179,-179,.1)==181);
    assert(Turn(-179,179,.1)==-181);
    assert(Turn(0,-90,1.)==-13);
    assert(Turn(0,90,-.1)==0.);
    double Yaw=0.;
    for(int I=0;I<30;++I) Yaw=Turn(Yaw,87.,1./30.);
    assert(std::abs(Yaw-87.)<.001);
}
