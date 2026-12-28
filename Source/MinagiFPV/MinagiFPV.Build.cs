using UnrealBuildTool;
public class MinagiFPV : ModuleRules
{
 public MinagiFPV(ReadOnlyTargetRules Target) : base(Target)
 {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "RenderCore", "RHI", "ImageWrapper", "ImageCore", "Slate", "SlateCore", "ApplicationCore" });
 }
}
