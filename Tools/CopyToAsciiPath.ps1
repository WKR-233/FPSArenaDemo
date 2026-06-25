param(
	[string]$SourceRoot = (Resolve-Path "$PSScriptRoot\..").Path,
	[string]$DestinationRoot = "D:\FPSArenaDemo"
)

$ErrorActionPreference = "Stop"

if ($SourceRoot -eq $DestinationRoot) {
	throw "Source and destination are the same path."
}

$sourcePath = Resolve-Path $SourceRoot
$DestinationRoot = [System.IO.Path]::GetFullPath($DestinationRoot)
$destinationParent = [System.IO.Path]::GetDirectoryName($DestinationRoot)

if (-not [string]::IsNullOrWhiteSpace($destinationParent) -and -not (Test-Path $destinationParent)) {
	[System.IO.Directory]::CreateDirectory($destinationParent) | Out-Null
}

[System.IO.Directory]::CreateDirectory($DestinationRoot) | Out-Null

$excludeDirs = @("Binaries", "DerivedDataCache", "Intermediate", "Saved", ".git", ".localappdata")

Get-ChildItem -LiteralPath $sourcePath -Force | ForEach-Object {
	if ($excludeDirs -contains $_.Name) {
		return
	}

	$target = Join-Path $DestinationRoot $_.Name
	Copy-Item -LiteralPath $_.FullName -Destination $target -Recurse -Force
}

Write-Host "Copied project to ASCII path: $DestinationRoot"
Write-Host "Next:"
Write-Host "  cd /d $DestinationRoot"
Write-Host "  powershell -ExecutionPolicy Bypass -File .\Tools\BuildEditor.ps1"
