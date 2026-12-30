using UnrealBuildTool;

public class SignalCamera : ModuleRules
{
	public SignalCamera(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "EnhancedInput" });
		PrivateDependencyModuleNames.Add("PhysicsCore");
	}
}
