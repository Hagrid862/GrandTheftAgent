using UnrealBuildTool;

public class GrandTheftAgent : ModuleRules
{
    public GrandTheftAgent(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        if (target.Platform == UnrealTargetPlatform.Mac) PublicFrameworks.Add("AVFoundation");
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        if (target.Configuration != UnrealTargetConfiguration.Shipping)
            PrivateDependencyModuleNames.Add("AudioMixer");
    }
}
