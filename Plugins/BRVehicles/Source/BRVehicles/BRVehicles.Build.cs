using UnrealBuildTool;

public class BRVehicles : ModuleRules
{
    public BRVehicles(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine",
            "BRCore",
            "GameplayTags", "GameplayAbilities",
            "ChaosVehicles", "PhysicsCore",
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "BRCharacter",
        });
    }
}
