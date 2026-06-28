using UnrealBuildTool;

public class BRGameplay : ModuleRules
{
    public BRGameplay(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine",
            "BRCore", "BRCharacter", "BRInventory",
            "GameplayAbilities", "GameplayTags",
            "AIModule",
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "BRNetworking", "BRCombat",
        });
    }
}
