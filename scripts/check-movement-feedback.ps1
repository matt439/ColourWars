[CmdletBinding()]
param(
    [ValidateSet('x64-debug', 'x64-release')]
    [string] $Preset = 'x64-debug',
    [switch] $SkipBuild,
    # Optional consecutive 720p frames, played at 60 fps. 90 frames cover the
    # current full jump and landing; the hard limit bounds storage and runtime.
    [ValidateRange(0, 180)]
    [int] $SequenceFrames = 0,
    # Paired on/off route sequences are four-player only by default; this adds
    # the one-player route (two more 720p frames per tick).
    [switch] $OnePlayerRouteSequences,
    [string] $OutputDirectory,
    # Debug CI may explicitly accept D3D11 software rendering. Such a run
    # establishes neither hardware visual acceptance nor performance acceptance.
    [switch] $AllowSoftwareAdapter,
    # Separate CI functional evidence, never hardware qualification.
    [switch] $HostedSoftwareFunctional,
    [string] $BuildDirectory
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot 'lib/check-path.ps1')
. (Join-Path $PSScriptRoot 'lib/check-diagnostics.ps1')
. (Join-Path $PSScriptRoot 'lib/probe-build.ps1')
. (Join-Path $PSScriptRoot 'lib/quiet-game.ps1')

if ($HostedSoftwareFunctional -and $AllowSoftwareAdapter) {
    throw 'Choose only one adapter evidence policy.'
}

if ($AllowSoftwareAdapter -and $Preset -eq 'x64-release') {
    throw '-AllowSoftwareAdapter is supported only by the x64-debug probe.'
}
if ($BuildDirectory -and -not $SkipBuild) {
    throw '-BuildDirectory requires -SkipBuild and an existing configured build.'
}

# Windows PowerShell 5.1 does not set PSScriptRoot during parameter defaults.
if (-not $OutputDirectory) {
    $OutputDirectory = Join-Path $PSScriptRoot '../out/validation/movement-feedback'
}

$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$build = if ($BuildDirectory) { Resolve-CheckFileSystemPath $BuildDirectory } else { Join-Path $repo "out/build/$Preset" }
$outputRoot = Resolve-CheckFileSystemPath $OutputDirectory
$run = Join-Path (Join-Path $outputRoot $Preset) ([Guid]::NewGuid().ToString('N'))
$captures = Join-Path $run 'captures'
$working = Join-Path $run 'working-directory'
$profile = Join-Path $run 'profile'
$null = New-Item -ItemType Directory -Path $run, $captures, $working, $profile -Force

foreach ($command in 'cmake', 'cl', 'git') {
    if (-not (Get-Command $command -ErrorAction SilentlyContinue)) {
        throw "Run this script from an x64 Visual Studio Developer shell ($command is missing)."
    }
}
if (-not $env:INCLUDE -or -not $env:LIB -or
    ($env:VSCMD_ARG_TGT_ARCH -and $env:VSCMD_ARG_TGT_ARCH -ne 'x64')) {
    throw 'This probe requires the x64 Visual Studio Developer environment.'
}

Push-Location -LiteralPath $repo
$previousPath = $env:PATH
$previousLocalAppData = $env:LOCALAPPDATA
$process = $null
$failure = $null
function Invoke-CheckedGit([string[]] $Arguments, [switch] $SingleLine) {
    $output = @(& git @Arguments)
    if ($LASTEXITCODE -ne 0) { throw "Git query failed ($LASTEXITCODE): $($Arguments -join ' ')" }
    if ($SingleLine) {
        if ($output.Count -lt 1 -or [string]::IsNullOrWhiteSpace([string]$output[0])) {
            throw "Git query returned empty output: $($Arguments -join ' ')"
        }
        return ([string]$output[0]).Trim()
    }
    return ,$output
}
try {
    $result = [ordered]@{
        outcome = 'failed'
        preset = $Preset
        build_directory = $build
        game_revision = (Invoke-CheckedGit @('rev-parse', 'HEAD') -SingleLine)
        engine_revision = (Invoke-CheckedGit @('-C', 'external/labrador', 'rev-parse', 'HEAD') -SingleLine)
        worktree_status = @(Invoke-CheckedGit @('status', '--short'))
        stage = 'movement_course'
        player_counts = @(1, 4)
        palette = 'blue_orange'
        weapons = @('sprayer', 'roller', 'sprayer', 'roller')
        adapter_policy = if ($HostedSoftwareFunctional) { 'hosted_software_functional_only' } elseif ($AllowSoftwareAdapter) { 'debug_hardware_or_software' } else { 'hardware_only' }
        hardware_acceptance = $false
        adapter_kind = 'unreported'
        device_line = ''
        rendering_scope = 'Scripted visual checks on the recorded adapter; software rendering establishes no hardware visual acceptance, and this probe establishes no performance acceptance.'
        inputs = 'Scripted pad-slot inputs at the real 60 Hz simulation step; no physical-device claim.'
        audio = 'Muted; this check establishes no listening acceptance.'
        isolated_bursts = 'Four controlled panes: takeoff, minimum landing, full landing, landing with takeoff numeric style. Birth/mid/late at real 4P camera scales, 720p/1080p/QHD; neutral fill and black keyline, distinct silhouettes, single-blend fade colours, enabled/disabled and frozen redraw, bounds including valid wide-keyline and tiny styles. Tiny style uses 16x inspection and no extra raster-bounds slack.'
        sequence_frames = $SequenceFrames
        route = [ordered]@{
            player_counts = @(1, 4)
            movement = 'Team A runs from rest and holds a full jump over the 800-980 short gap; Team B runs left on its runway and jumps short of the return step. Aim sweeps 2pi per 90 ticks.'
            checks = 'Per tick: one update, feedback on/off redraw of the same state, simulation unchanged, differences inside culling bounds and under 1% of a pane. Takeoff on press, landing on the authored platform, horizontal camera pan in every view; takeoff/landing captured at 720p/1080p/QHD.'
            sequence_start_tick = 45
            sequence_players = if ($OnePlayerRouteSequences) { @(1, 4) } else { @(4) }
        }
        profile = $profile
        diagnostic = ''
    }
    $previousQuietGame = Enter-QuietGame
}
catch {
    Pop-Location
    throw
}
try {
    if (-not $SkipBuild) {
        Write-Host "Configure and build $Preset; logs: $run"
        Invoke-ProbeLogged -Command 'cmake' -Arguments @('--preset', $Preset) `
            -LogPath (Join-Path $run 'configure.log')
        Invoke-ProbeLogged -Command 'cmake' -Arguments @('--build', '--preset', $Preset, '--parallel', '1') `
            -LogPath (Join-Path $run 'build.log')
    }
    $probeBuild = Get-ProbeBuild -Repo $repo -Preset $Preset -BuildDirectory $build -RequiredContent @('presentation.json')
    $cache = $probeBuild.Cache
    $debug = $probeBuild.Debug
    $gameDirectory = $probeBuild.GameDirectory
    $installed = $probeBuild.Installed
    $libraries = $probeBuild.Libraries
    $source = Join-Path $PSScriptRoot 'probes/movement_feedback_visual.cpp'
    $executable = Join-Path $run 'movement_feedback_visual.exe'
    $responseFile = Join-Path $run 'compile.rsp'
    $arguments = @($probeBuild.CompileArguments)
    if ($debug) { $arguments += '/Zi' }
    $arguments += @((ConvertTo-ProbeResponsePath $source), ('/Fe:' + (ConvertTo-ProbeResponsePath $executable)),
        ('/Fo:' + (ConvertTo-ProbeResponsePath (Join-Path $run 'movement_feedback_visual.obj'))))
    $arguments += @($libraries | ForEach-Object { ConvertTo-ProbeResponsePath $_ })
    $arguments += $probeBuild.WindowsLibraries
    $arguments | Out-File -LiteralPath $responseFile -Encoding unicode
    Write-Host "Compile movement feedback visual probe ($Preset)"
    Invoke-ProbeLogged -Command $cache.CMAKE_CXX_COMPILER -Arguments @("@$responseFile") `
        -LogPath (Join-Path $run 'compile.log')

    $result.staged_content_hashes = @(
        'manifest.json', 'tuning.json', 'presentation.json', 'levels/movement_course.json' |
        ForEach-Object {
            [ordered]@{ path = $_; sha256 = (Get-FileHash -LiteralPath (Join-Path $gameDirectory $_)).Hash }
        }
    )
    $env:PATH = "$gameDirectory;$previousPath"
    $env:LOCALAPPDATA = $profile
    $process = Start-Process -FilePath $executable -WindowStyle Hidden -PassThru `
        -WorkingDirectory $working -ArgumentList @((ConvertTo-ProbeResponsePath $gameDirectory),
            (ConvertTo-ProbeResponsePath $captures), $SequenceFrames.ToString(),
            $(if ($OnePlayerRouteSequences) { '1' } else { '0' }),
            $(if ($AllowSoftwareAdapter) { '1' } else { '0' }),
            $(if ($HostedSoftwareFunctional) { '1' } else { '0' })) `
        -RedirectStandardOutput (Join-Path $run 'run.log') `
        -RedirectStandardError (Join-Path $run 'run.err')
    $null = $process.Handle
    $env:PATH = $previousPath
    $env:LOCALAPPDATA = $previousLocalAppData
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while (-not $process.WaitForExit(1000)) {
        if ($timer.Elapsed.TotalSeconds -gt 600) { throw 'Visual probe exceeded its 600-second runtime limit.' }
    }
    $process.WaitForExit()
    $runOutput = @(Get-Content -LiteralPath (Join-Path $run 'run.log'))
    $runOutput | ForEach-Object { Write-Host $_ }
    $deviceLines = @($runOutput | Where-Object { $_ -match '^DEVICE ' })
    if ($deviceLines.Count -eq 1) {
        $result.device_line = $deviceLines[0]
        if ($deviceLines[0] -match '(?:^| )kind=(hardware|software|null_device|unknown)(?: |$)') {
            $result.adapter_kind = $Matches[1]
        }
    }
    if ($process.ExitCode -ne 0) {
        Get-Content -LiteralPath (Join-Path $run 'run.err') | ForEach-Object { Write-Host $_ }
        throw "Visual probe exited with $($process.ExitCode)."
    }
    if ($deviceLines.Count -ne 1 -or
        $result.adapter_kind -notin @('hardware', 'software') -or
        ($HostedSoftwareFunctional -and $result.adapter_kind -ne 'software') -or
        ($result.adapter_kind -eq 'software' -and -not ($AllowSoftwareAdapter -or $HostedSoftwareFunctional))) {
        throw 'The probe did not report one adapter matching the requested policy.'
    }
    Assert-CheckDiagnostics -Lines @(Get-Content -LiteralPath (Join-Path $run 'run.err')) `
        -AllowDebugAdapter:$debug -AllowSoftwareTestAdapter:($HostedSoftwareFunctional -or $AllowSoftwareAdapter)
    if (Test-Path -LiteralPath (Join-Path $profile 'ColourWars/save_data.json')) {
        throw 'The visual probe unexpectedly created a save.'
    }
    $result.outcome = 'passed'
    $result.diagnostic = 'Matched feedback frames, isolated puff art/strength/bounds matrix, resolution matrix, suspended redraw and the moving aim-swept route passed. Visual review remains separate.'
}
catch {
    $failure = $_
    $result.diagnostic = $_.Exception.Message
}
finally {
    $env:PATH = $previousPath
    $env:LOCALAPPDATA = $previousLocalAppData
    Exit-QuietGame $previousQuietGame
    if ($null -ne $process) {
        if (-not $process.HasExited) {
            # Only this isolated probe; it owns no player save or session.
            $process.Kill()
            $null = $process.WaitForExit(3000)
        }
        $process.Dispose()
    }
    $result | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $run 'result.json') -Encoding utf8
    Write-Host "Movement feedback evidence: $run"
    Pop-Location
}
if ($null -ne $failure) { throw $failure }
