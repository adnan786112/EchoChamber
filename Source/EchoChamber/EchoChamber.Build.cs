// Copyright 2024 Echo Chamber. All Rights Reserved.

using UnrealBuildTool;

public class EchoChamber : ModuleRules
{
    public EchoChamber(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicIncludePaths.AddRange(new string[]
        {
            "EchoChamber/Public",
            "EchoChamber"
        });

        PrivateIncludePaths.AddRange(new string[]
        {
            "EchoChamber/Private"
        });

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "Niagara"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Slate",
            "SlateCore"
        });
    }
}
