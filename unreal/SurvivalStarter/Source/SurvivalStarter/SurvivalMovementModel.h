#pragma once
namespace SurvivalMovement
{
    constexpr float WalkSpeed=360.f,SprintSpeed=600.f,CrouchSpeed=180.f;
    /** Sprint is mutually exclusive with crouching, backpack focus and exhaustion. */
    inline bool CanSprint(bool Requested,bool CrouchHeld,bool Crouched,bool Backpack,bool Energy,bool Moving)
    {return Requested && !CrouchHeld && !Crouched && !Backpack && Energy && Moving;}
}
