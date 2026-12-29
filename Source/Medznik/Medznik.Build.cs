using UnrealBuildTool;

public class Medznik : ModuleRules
{
    public Medznik(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateIncludePaths.Add(ModuleDirectory);
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] {
            "AudioMixer", "AudioExtensions", "ImageCore", "ImageWrapper", "RenderCore", "RHI", "Slate", "SlateCore"
        });
    }
}
