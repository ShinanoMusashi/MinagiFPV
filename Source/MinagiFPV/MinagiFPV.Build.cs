using UnrealBuildTool;
public class MinagiFPV : ModuleRules
{
 public MinagiFPV(ReadOnlyTargetRules Target) : base(Target)
 {
  if (Target.Platform == UnrealTargetPlatform.Mac)
  {
   PublicFrameworks.AddRange(new string[] { "IOKit", "CoreFoundation" });
  }
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "RenderCore", "RHI", "ImageWrapper", "ImageCore", "Slate", "SlateCore", "ApplicationCore", "AudioMixer" });
 }
}
