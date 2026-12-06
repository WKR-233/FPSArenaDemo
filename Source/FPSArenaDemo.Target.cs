using UnrealBuildTool;
using System.Collections.Generic;

public class FPSArenaDemoTarget : TargetRules
{
	public FPSArenaDemoTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6;
		ExtraModuleNames.Add("FPSArenaDemo");
	}
}
