param(
	[string]$UnrealRoot = "E:\offic\UE_5.3",
	[string]$ProjectRoot = (Resolve-Path "$PSScriptRoot\..").Path
)

$ErrorActionPreference = "Stop"

$buildBat = Join-Path $UnrealRoot "Engine\Build\BatchFiles\Build.bat"
$projectFile = Join-Path $ProjectRoot "FPSArenaDemo.uproject"

if ($ProjectRoot -cmatch "[^\x00-\x7F]") {
	Write-Warning "The project path contains non-ASCII characters: $ProjectRoot"
	Write-Warning "UnrealBuildTool/MSVC may fail when generating PCH files. Prefer D:\FPSArenaDemo or another English-only path."
}

if (-not (Test-Path $buildBat)) {
	throw "Build.bat not found: $buildBat"
}

if (-not (Test-Path $projectFile)) {
	throw "Project file not found: $projectFile"
}

& $buildBat FPSArenaDemoEditor Win64 Development $projectFile -WaitMutex -FromMsBuild

if ($LASTEXITCODE -ne 0) {
	throw "UnrealBuildTool failed with exit code $LASTEXITCODE"
}

Write-Host "FPSArenaDemoEditor build completed."
