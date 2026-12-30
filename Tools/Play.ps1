param(
    [ValidateSet('Play','Host','Join','Review','Editor','Build','Package','Smoke')]
    [string] $Mode = 'Play',
    [string] $Address = '127.0.0.1',
    [string] $EngineRoot = $env:UE59_ROOT,
    [switch] $SkipBuild
)
$ErrorActionPreference = 'Stop'
if (!$EngineRoot) {
    $EngineRoot = (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).'5.9'
    if (!$EngineRoot) { $EngineRoot = "$env:ProgramFiles\Epic Games\UE_5.9" }
}
$root = Split-Path $PSScriptRoot -Parent
$project = Join-Path $root DeadWeight.uproject
$batch = "$EngineRoot\Engine\Build\BatchFiles"
$editor = "$EngineRoot\Engine\Binaries\Win64\UnrealEditor.exe"
if (!(Test-Path -LiteralPath $editor)) { throw "Set UE59_ROOT to your Unreal 5.9 installation" }
if (!$SkipBuild) {
    & "$batch\Build.bat" DeadWeightEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=5
    if ($LASTEXITCODE) { throw "Editor target failed" }
}
if ($Mode -eq 'Build') { return }
if ($Mode -eq 'Package') {
    $out = Join-Path $root 'Saved\Package'
    & "$batch\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -package -prereqs -nodebuginfo -archive "-archivedirectory=$out"
    if ($LASTEXITCODE) { throw "Failed to package" }
    return
}
$flags = @('"' + $project + '"')
if ($Mode -eq 'Host') { $flags += '/Game/Maps/Causeway?listen' }
if ($Mode -eq 'Join') {
    if ($Address -notmatch '^[A-Za-z0-9.:\-]+$') { throw 'Expected a host address' }
    $flags += $Address
}
if ($Mode -ne 'Editor') { $flags += @('-game','-windowed','-ResX=1440','-ResY=810','-NoSplash') }
if ($Mode -eq 'Review') {
    New-Item -ItemType Directory -Path "$root\Saved\Progress" -Force | Out-Null
    $flags += @('-DWReview','-Unattended','-NoSound')
}
if ($Mode -eq 'Smoke') { $flags += @('-DWSmoke','-NullRHI','-NoSound','-Unattended') }
if ($Mode -eq 'Editor') { $flags += '-NoLiveCoding' }
$proc = Start-Process -FilePath $editor -ArgumentList $flags -PassThru -WindowStyle $(if ($Mode -eq 'Smoke') { 'Hidden' } else { 'Normal' })
if ($Mode -in 'Review','Smoke') {
    $proc.WaitForExit()
    if ($proc.ExitCode) { throw "UE exited with $($proc.ExitCode)" }
} else { Write-Output "Launched $Mode, PID $($proc.Id)" }
