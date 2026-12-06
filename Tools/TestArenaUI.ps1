param(
    [string]$UnrealRoot = "E:\offic\UE_5.6"
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$editor = Join-Path $UnrealRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$project = Join-Path $root "FPSArenaDemo.uproject"
$script = Join-Path $PSScriptRoot "VerifyArenaUI.py"
$settings = "[/Script/UnrealEd.LevelEditorPlaySettings]"
foreach ($count in 1, 2) {
    $mode = if ($count -eq 1) { "PIE_Standalone" } else { "PIE_ListenServer" }
    $log = Join-Path $root "Saved\Logs\VerifyArenaUI-$count.log"
    $options = @("PlayNetMode=$mode", "PlayNumberOfClients=$count", "RunUnderOneProcess=True",
        "NewWindowWidth=1152", "NewWindowHeight=648", "ClientWindowWidth=1152", "ClientWindowHeight=648")
    $ini = ($options | ForEach-Object { "${settings}:$_" }) -join ","
    $arguments = @($project, "-ExecutePythonScript=$script", "-abslog=$log", "-ini:EditorPerProjectUserSettings:$ini",
        "-d3d11", "-RenderOffscreen", "-unattended", "-nosplash", "-NoSound", "-NoP4")
    if ($count -eq 2) { $arguments += "-ArenaUITwoPlayers" }
    & $editor @arguments | Out-Null
    if ($LASTEXITCODE -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch "ARENA UI PASSED players=$count" -Quiet)) {
        throw "PIE UI verification failed. See $log"
    }
    Write-Host "Passed ($mode). $log"
}
