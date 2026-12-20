#pragma once
#include "SurvivalAvatarModel.h"
class UProceduralMeshComponent;
namespace SurvivalAvatar {
    using Pose=Point(*)(Point);
    /** Refresh a collision-free, clothed mesh from the selected profile. */
    bool Rebuild(UProceduralMeshComponent& Mesh,const Profile& Style,Pose PoseVertex=nullptr);
}
