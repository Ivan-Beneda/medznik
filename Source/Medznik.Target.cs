using UnrealBuildTool;

public class MedznikTarget : TargetRules
{
    public MedznikTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Medznik");
    }
}
