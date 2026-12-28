using UnrealBuildTool;
using System.Collections.Generic;

public class TPSArenaDemoTarget : TargetRules
{
	public TPSArenaDemoTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6;
		ExtraModuleNames.Add("TPSArenaDemo");
	}
}
