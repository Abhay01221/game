using UnrealBuildTool;

public class BRNetworking : ModuleRules
{
    public BRNetworking(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine",
            "BRCore", "NetCore",
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "BRCharacter",
        });
    }
}
