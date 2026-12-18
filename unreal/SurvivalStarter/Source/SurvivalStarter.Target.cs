using UnrealBuildTool;
using System.Collections.Generic;

/** Builds the playable SurvivalStarter target. */
public class SurvivalStarterTarget : TargetRules
{
    /** Registers the main game module for this executable. */
    public SurvivalStarterTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("SurvivalStarter");
    }
}
