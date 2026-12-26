using UnrealBuildTool;

public class Seuil : ModuleRules
{
    public Seuil(ReadOnlyTargetRules Target) : base(Target)
    {
        PrivateDependencyModuleNames.Add("AudioMixer");
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "SlateCore", "UMG", "Slate", "NavigationSystem" });
    }
}
