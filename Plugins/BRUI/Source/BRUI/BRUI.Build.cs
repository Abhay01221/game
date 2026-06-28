using UnrealBuildTool;

public class BRUI : ModuleRules
{
    public BRUI(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore",
            "BRCore", "BRCharacter", "BRInventory", "BRGameplay",
            "GameplayTags",
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "CommonUI", "CommonInput",
        });
    }
}
