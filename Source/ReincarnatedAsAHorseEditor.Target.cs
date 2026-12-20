using UnrealBuildTool;

public class ReincarnatedAsAHorseEditorTarget : TargetRules
{
    public ReincarnatedAsAHorseEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("HorseGame");
    }
}
