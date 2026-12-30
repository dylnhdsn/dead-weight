<#
.SYNOPSIS
Checks the two-player network path using two headless game processes on loopback.
.EXAMPLE
.\Tools\TestLan.ps1
.EXAMPLE
.\Tools\TestLan.ps1 -PackageRoot .\Saved\Package\Windows
.NOTES
Build the editor target or Win64 Development package first. The test does not
build anything or modify the hideout. Each run retains its own logs in TEMP.
#>
[CmdletBinding()]
param(
    [string] $PackageRoot,
    [string] $EngineRoot = $env:UE59_ROOT,
    [ValidateRange(10, 600)] [int] $TimeoutSeconds = 150
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$project = Join-Path $root 'DeadWeight.uproject'
if ($PackageRoot) {
    # Bypass the launcher so the process handle belongs to the actual game.
    $directory = (Resolve-Path -LiteralPath $PackageRoot).Path
    $binary = Join-Path $directory 'DeadWeight\Binaries\Win64\DeadWeight.exe'
    if (!(Test-Path -LiteralPath $binary -PathType Leaf)) {
        $binary = Join-Path $directory 'Windows\DeadWeight\Binaries\Win64\DeadWeight.exe'
    }
} else {
    if (!$EngineRoot) {
        $EngineRoot = (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).'5.9'
    }
    if (!$EngineRoot) {
        $EngineRoot = "$env:ProgramFiles\Epic Games\UE_5.9"
        if (!(Test-Path -LiteralPath $EngineRoot)) { $EngineRoot = "$env:USERPROFILE\Epic Games\UE_5.9" }
    }
    $binary = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
    if (!(Test-Path -LiteralPath "$root\Binaries\Win64\UnrealEditor-DeadWeight.dll" -PathType Leaf)) {
        throw 'Build DeadWeightEditor first with Tools\Play.ps1 -Mode Build'
    }
}
if (!(Test-Path -LiteralPath $binary -PathType Leaf)) { throw "Game binary missing at $binary" }

$run = Join-Path $env:TEMP ('DW-LAN-' + [guid]::NewGuid().ToString('N'))
New-Item -Path $run -ItemType Directory | Out-Null
$serverLog = Join-Path $run 'host.log'
$clientLog = Join-Path $run 'client.log'
$serverProcess = $clientProcess = $null
$clock = [Diagnostics.Stopwatch]::StartNew()

function Start-DeadWeightPeer([string] $Url, [string] $Log, [int] $ListenPort = 0) {
    $launch = @()
    if (!$PackageRoot) { $launch += '"' + $project + '"' }
    $launch += $Url
    if (!$PackageRoot) {
        $launch += @('-game', '-NoLiveCoding')
        # Keep the editor's MCP port available to the interactive session.
        $launch += '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
    }
    if ($ListenPort) { $launch += "-port=$ListenPort" }
    $launch += @('-DWTest', '-NullRHI', '-unattended', '-NoSound', '-NoSplash',
        '-NoCrashDialog', '-NoSteam', '-MULTIHOME=127.0.0.1', '-FORCELOGFLUSH')
    $launch += '-ABSLOG="' + $Log + '"'
    Start-Process -FilePath $binary -WorkingDirectory (Split-Path $binary -Parent) -ArgumentList $launch -WindowStyle Hidden -PassThru
}

function Read-DeadWeightLog([string] $Path) {
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) { return '' }
    try {
        $file = [IO.File]::Open($Path, 'Open', 'Read', 'ReadWrite')
        try {
            $reader = [IO.StreamReader]::new($file)
            try { return $reader.ReadToEnd() } finally { $reader.Dispose() }
        } finally { $file.Dispose() }
    } catch [IO.IOException] { return '' }
}

try {
    # Ask the OS for an available UDP port. The client must then join this
    # specific host and return an input packet, even if another game is open.
    $socket = [Net.Sockets.UdpClient]::new([Net.IPEndPoint]::new([Net.IPAddress]::Loopback, 0))
    try { $port = $socket.Client.LocalEndPoint.Port } finally { $socket.Dispose() }
    Write-Host "Dead Weight test on 127.0.0.1:$port. Logs in $run"
    $serverProcess = Start-DeadWeightPeer '/Game/Maps/Causeway?listen' $serverLog $port
    $status = 'listen server startup'
    $passed = $false
    while ($clock.Elapsed.TotalSeconds -lt $TimeoutSeconds) {
        if ($serverProcess.HasExited) { throw "Host exited early with code $($serverProcess.ExitCode)" }
        if ($clientProcess -and $clientProcess.HasExited) { throw "Client exited early with code $($clientProcess.ExitCode)" }
        $serverText = Read-DeadWeightLog $serverLog
        $clientText = Read-DeadWeightLog $clientLog
        $failurePattern = 'Fatal error:|Unhandled Exception:|NetworkFailure:|TravelFailure:|Error initializing the network'
        if ($serverText -match $failurePattern -or $clientText -match $failurePattern) {
            throw "Unreal reported $($Matches[0]) during $status"
        }
        if (!$clientProcess) {
            if ($serverText -match '\bDW ready mode=2\b' -and $serverText -match '\bDW joined slot 0\b') {
                Write-Host "Listen server ready (PID $($serverProcess.Id)). Connecting client."
                $clientProcess = Start-DeadWeightPeer "127.0.0.1:$port" $clientLog
                $status = 'remote login'
            }
        } elseif ($serverText -match '\bDW joined slot 1\b') {
            $status = 'remote input and authoritative frame delivery'
            if ($serverText -match '\bDW remote input seat 1\b' -and
                $clientText -match '\bDW received frame ([1-9][0-9]*) seat 1\b') {
                $frame = $Matches[1]
                $passed = $true
                break
            }
        }
        Start-Sleep -Milliseconds 250
    }
    if (!$passed) { throw "Exceeded ${TimeoutSeconds}s waiting for $status" }
} catch {
    foreach ($path in @($serverLog, $clientLog)) {
        Write-Host "Diagnostics from $path"
        (Read-DeadWeightLog $path) -split '\r?\n' |
            Where-Object { $_ -match 'DW |Error:|Fatal|Failure|LogNet:|listening on port' } |
            Select-Object -Last 18 | ForEach-Object { Write-Host "  $_" }
    }
    throw
} finally {
    # Never stop by executable name or PID search. Other Unreal sessions may be running.
    $cleanupFailures = @()
    foreach ($peer in @($clientProcess, $serverProcess)) {
        if (!$peer) { continue }
        try {
            if (!$peer.HasExited) {
                $peer.Kill()
                if (!$peer.WaitForExit(5000)) { $cleanupFailures += $peer.Id }
            }
        } catch {
            if (!$peer.HasExited) { $cleanupFailures += $peer.Id }
        } finally { $peer.Dispose() }
    }
    if ($cleanupFailures.Count) { throw "Failed to stop test processes $cleanupFailures" }
}
Write-Output "DW_LAN_PASS port=$port seat=1 frame=$frame input=received logs=$run"
