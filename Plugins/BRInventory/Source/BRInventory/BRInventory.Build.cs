using UnrealBuildTool;

public class BRInventory : ModuleRules
{
    public BRInventory(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine",
            "BRCore", "BRCombat",
            "GameplayTags", "GameplayAbilities",
        });

        // ABRPickupActor.cpp needs character include — private only
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "BRCharacter",
        });
    }
}
