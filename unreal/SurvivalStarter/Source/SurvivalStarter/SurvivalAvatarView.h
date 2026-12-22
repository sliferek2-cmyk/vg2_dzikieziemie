#pragma once
#include "SurvivalAvatarModel.h"
#include "Templates/Function.h"
class UProceduralMeshComponent;
namespace SurvivalAvatar {
    using Pose=TFunction<Point(Point)>;
    /** Refresh a collision-free, clothed mesh from the selected profile. */
    bool Rebuild(UProceduralMeshComponent& Mesh,const Profile& Style,const Pose& PoseVertex={});
}
