param(
	[string]$UnrealRoot = "E:\offic\UE_5.6",
	[string]$ProjectRoot = (Resolve-Path "$PSScriptRoot\..").Path
)

$ErrorActionPreference = "Stop"

$editorExe = Join-Path $UnrealRoot "Engine\Binaries\Win64\UnrealEditor.exe"
$projectFile = Join-Path $ProjectRoot "FPSArenaDemo.uproject"

if (-not (Test-Path $editorExe)) {
	throw "UnrealEditor.exe not found: $editorExe"
}

Start-Process -FilePath $editorExe -ArgumentList "`"$projectFile`""
