using UnrealBuildTool;

public class ReincarnatedAsAHorseTarget : TargetRules
{
    public ReincarnatedAsAHorseTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("HorseGame");
    }
}
