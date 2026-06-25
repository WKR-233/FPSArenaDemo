using UnrealBuildTool;
using System.Collections.Generic;

public class FPSArenaDemoTarget : TargetRules
{
	public FPSArenaDemoTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_3;
		ExtraModuleNames.Add("FPSArenaDemo");
	}
}
