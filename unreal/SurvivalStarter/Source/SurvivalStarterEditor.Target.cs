using UnrealBuildTool;
using System.Collections.Generic;

/** Builds the editor target for the survival prototype. */
public class SurvivalStarterEditorTarget : TargetRules
{
    /** Registers the game module for Unreal Editor. */
    public SurvivalStarterEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("SurvivalStarter");
    }
}
