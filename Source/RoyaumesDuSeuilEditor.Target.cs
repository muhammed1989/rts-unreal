using UnrealBuildTool;

public class RoyaumesDuSeuilEditorTarget : TargetRules
{
    public RoyaumesDuSeuilEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Seuil");
    }
}
