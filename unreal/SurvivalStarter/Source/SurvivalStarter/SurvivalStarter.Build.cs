using UnrealBuildTool;

/** Defines the runtime modules required for the survival prototype. */
public class SurvivalStarter : ModuleRules
{
    /** Configures Unreal's C++ build rules. */
    public SurvivalStarter(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "PhysicsCore", "InputCore", "UMG", "Slate", "SlateCore", "ProceduralMeshComponent", "Json" });
    }
}
