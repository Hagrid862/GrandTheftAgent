using UnrealBuildTool;

public class GrandTheftAgentEditorTarget : TargetRules
{
    public GrandTheftAgentEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("GrandTheftAgent");
    }
}
