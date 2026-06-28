using UnrealBuildTool;

public class BRCharacter : ModuleRules
{
    public BRCharacter(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine",
            "BRCore", "BRNetworking",
            "GameplayAbilities", "GameplayTags",
            "EnhancedInput",
            "NetCore",
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "BRInventory",
        });
    }
}
