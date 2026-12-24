using UnrealBuildTool;

public class RoyaumesDuSeuilTarget : TargetRules
{
    public RoyaumesDuSeuilTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Seuil");
    }
}
