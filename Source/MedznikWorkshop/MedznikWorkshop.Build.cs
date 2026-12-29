using UnrealBuildTool;

public class MedznikWorkshop : ModuleRules
{
    public MedznikWorkshop(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] {
            "StaticMeshDescription", "MeshDescription", "ImageCore", "ImageWrapper",
            "SkeletalMeshDescription", "SkeletalMeshUtilitiesCommon", "AnimationCore",
            "AssetRegistry", "MaterialEditor", "RenderCore", "RHI", "UnrealEd"
        });
    }
}
