using UnrealBuildTool;

public class BattleRoyale : ModuleRules
{
    public BattleRoyale(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine",
            "BRCore", "BRGameplay", "BRCharacter",
            "BRCombat", "BRInventory", "BRVehicles",
            "BRUI", "BRNetworking"
        });
    }
}
