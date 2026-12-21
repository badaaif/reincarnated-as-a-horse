using UnrealBuildTool;

public class HorseGame : ModuleRules
{
    public HorseGame(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "ApplicationCore", "ProceduralMeshComponent" });
        // Feature code includes shared headers by module-relative path, e.g. "Foundation/PastureFeature.h".
        PublicIncludePaths.Add(ModuleDirectory);
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
    }
}
