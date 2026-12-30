using UnrealBuildTool;
public class DeadWeight : ModuleRules
{
    public DeadWeight(ReadOnlyTargetRules Target) : base(Target)
    {
        PrivateDependencyModuleNames.Add("ImageCore");
        bUseUnity = false;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Slate", "SlateCore"
        });
    }
}
