using UnrealBuildTool;

public class BRCore : ModuleRules
{
    public BRCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine",
            "GameplayTags", "GameplayAbilities",
            "NativeGameplayTags",
        });
    }
}
