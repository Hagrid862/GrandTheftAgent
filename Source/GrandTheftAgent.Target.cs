using UnrealBuildTool;

public class GrandTheftAgentTarget : TargetRules
{
    public GrandTheftAgentTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("GrandTheftAgent");
    }
}
