using UnrealBuildTool;

public class BRCombat : ModuleRules
{
    public BRCombat(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine",
            "BRCore",
            "GameplayAbilities", "GameplayTags",
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "BRCharacter", "BRInventory", "BRNetworking",
            "ChaosPhysics", "PhysicsCore",
        });
    }
}
