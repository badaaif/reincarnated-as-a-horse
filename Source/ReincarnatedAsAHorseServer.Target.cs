using UnrealBuildTool;

public class ReincarnatedAsAHorseServerTarget : TargetRules
{
    public ReincarnatedAsAHorseServerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("HorseGame");
    }
}
