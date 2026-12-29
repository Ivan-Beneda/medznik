using UnrealBuildTool;

public class MedznikEditorTarget : TargetRules
{
    public MedznikEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.AddRange(new[] { "Medznik", "MedznikWorkshop" });
    }
}
