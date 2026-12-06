param(
	[string]$UnrealRoot = "E:\offic\UE_5.6",
	[string]$ProjectRoot = (Resolve-Path "$PSScriptRoot\..").Path
)

$ErrorActionPreference = "Stop"

$templateContent = Join-Path $UnrealRoot "Templates\TP_FirstPerson\Content"
$projectContent = Join-Path $ProjectRoot "Content"

if (-not (Test-Path $templateContent)) {
	throw "First Person template content not found: $templateContent"
}

New-Item -ItemType Directory -Force -Path $projectContent | Out-Null
Copy-Item -Path (Join-Path $templateContent "*") -Destination $projectContent -Recurse -Force

Write-Host "Copied official First Person template content to $projectContent"
