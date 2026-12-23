[CmdletBinding()]
param(
    [ValidateSet('x64-debug', 'x64-release')]
    [string] $Preset = 'x64-debug',
    [switch] $SkipBuild,
    # Compile the probe, then stop: no window, GPU or capture.
    [switch] $CompileOnly,
    # Software-only functional evidence, never hardware acceptance.
    [switch] $HostedSoftwareFunctional,
    [string] $OutputDirectory,
    [string] $BuildDirectory
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot 'lib/check-path.ps1')
. (Join-Path $PSScriptRoot 'lib/check-diagnostics.ps1')
. (Join-Path $PSScriptRoot 'lib/probe-build.ps1')
. (Join-Path $PSScriptRoot 'lib/quiet-game.ps1')

if ($BuildDirectory -and -not $SkipBuild) {
    throw '-BuildDirectory requires -SkipBuild and an existing configured build.'
}

# Windows PowerShell 5.1 does not set PSScriptRoot during parameter defaults.
if (-not $OutputDirectory) {
    $OutputDirectory = Join-Path $PSScriptRoot '../out/validation/paint-fx'
}

# Lossless PPMs and native-size crops remain available. Each sheet contains
# one resolution/palette/role so reading it never enlarges the effects.
function Write-ContactSheet {
    param([string] $CaptureDirectory)
    . (Join-Path $PSScriptRoot 'lib/drawing-references.ps1')
    if (-not ('ColourWarsPaintFxPpm' -as [type])) {
        Add-Type -ReferencedAssemblies $DrawingReferences -TypeDefinition @"
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
public static class ColourWarsPaintFxPpm {
    public static void Convert(string source, string target) {
        byte[] bytes = File.ReadAllBytes(source);
        string header = Encoding.ASCII.GetString(bytes, 0, Math.Min(64, bytes.Length));
        Match match = Regex.Match(header, @"^P6\n(\d+) (\d+)\n255\n");
        if (!match.Success) throw new InvalidDataException("Unsupported PPM header: " + source);
        int width = int.Parse(match.Groups[1].Value);
        int height = int.Parse(match.Groups[2].Value);
        if (bytes.Length != match.Length + width * height * 3)
            throw new InvalidDataException("PPM length mismatch: " + source);
        using (Bitmap bitmap = new Bitmap(width, height, PixelFormat.Format24bppRgb)) {
            BitmapData data = bitmap.LockBits(new Rectangle(0, 0, width, height),
                ImageLockMode.WriteOnly, PixelFormat.Format24bppRgb);
            try {
                byte[] pixels = new byte[data.Stride * height];
                int offset = match.Length;
                for (int y = 0; y < height; ++y) {
                    for (int x = 0; x < width; ++x) {
                        int destination = y * data.Stride + x * 3;
                        pixels[destination] = bytes[offset + 2];
                        pixels[destination + 1] = bytes[offset + 1];
                        pixels[destination + 2] = bytes[offset];
                        offset += 3;
                    }
                }
                Marshal.Copy(pixels, 0, data.Scan0, pixels.Length);
            }
            finally { bitmap.UnlockBits(data); }
            bitmap.Save(target, ImageFormat.Png);
        }
    }
}
"@
    }
    $groups = @{}
    foreach ($file in Get-ChildItem -LiteralPath $CaptureDirectory -Filter '*.ppm' -File | Sort-Object Name) {
        $png = [IO.Path]::ChangeExtension($file.FullName, '.png')
        [ColourWarsPaintFxPpm]::Convert($file.FullName, $png)
        if ($file.BaseName -match '^(\d+x\d+-(?:blue_orange|pink_green|blue_yellow))-(shots|impact|runoff)-.*-crop$') {
            $key = $Matches[1] + '-' + $Matches[2]
            if (-not $groups.ContainsKey($key)) { $groups[$key] = [Collections.Generic.List[object]]::new() }
            $groups[$key].Add([pscustomobject]@{
                name = $file.BaseName.Substring($Matches[1].Length + 1).Replace('-crop', '')
                path = $png
            })
        }
    }
    if ($groups.Count -eq 0) { throw 'No paint-effect crops were captured.' }
    foreach ($key in $groups.Keys | Sort-Object) {
        $items = $groups[$key]
        $sheet = [Drawing.Bitmap]::new(232 * 4, 200 * [int][Math]::Ceiling($items.Count / 4.0))
        $graphics = $null
        $font = $null
        try {
            $graphics = [Drawing.Graphics]::FromImage($sheet)
            $graphics.Clear([Drawing.Color]::FromArgb(238, 238, 238))
            $font = [Drawing.Font]::new('Arial', 8)
            for ($index = 0; $index -lt $items.Count; ++$index) {
                $x = ($index % 4) * 232 + 8
                $y = [int][Math]::Floor($index / 4.0) * 200 + 4
                $graphics.DrawString($items[$index].name, $font, [Drawing.Brushes]::Black,
                    [Drawing.RectangleF]::new($x, $y, 216, 32))
                $bitmap = [Drawing.Bitmap]::FromFile($items[$index].path)
                try { $graphics.DrawImageUnscaled($bitmap, $x, $y + 32) }
                finally { $bitmap.Dispose() }
            }
            $sheet.Save((Join-Path $CaptureDirectory ($key + '-contact.png')), [Drawing.Imaging.ImageFormat]::Png)
        }
        finally {
            if ($null -ne $font) { $font.Dispose() }
            if ($null -ne $graphics) { $graphics.Dispose() }
            $sheet.Dispose()
        }
    }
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
        adapter_policy = if ($HostedSoftwareFunctional) { 'hosted_software_functional_only' } else { 'hardware_only' }
        device_line = $null
        hardware_acceptance = $false
        rendering_scope = 'Scripted pixel assertions only. Hosted software is not hardware or performance acceptance; human review remains separate.'
        outcome = 'failed'
        preset = $Preset
        build_directory = $build
        game_revision = (Invoke-CheckedGit @('rev-parse', 'HEAD') -SingleLine)
        engine_revision = (Invoke-CheckedGit @('-C', 'external/labrador', 'rev-parse', 'HEAD') -SingleLine)
        worktree_status = @(Invoke-CheckedGit @('status', '--short'))
        stage = 'movement_course'
        player_counts = @(1, 4)
        yard_fill_cue = 'Controlled baffle at 1280x720 in two and four panes. Ready/cooling source and destination marks, early and late sweep pixels, a stationary reduced-effects trace over both changed runs excluding friendly paint, and rearmed shapes.'
        resolutions = @('1280x720', '1920x1080', '2560x1440')
        # Capped by camera.minimum_world_width in a quarter pane, not in a full view.
        camera_scales = [ordered]@{
            four_view = @(0.5, 0.75, 1.0)
            one_view_runoff = @(0.6666667, 1.0, 1.3333333)
        }
        palettes = @('blue_orange', 'pink_green', 'blue_yellow')
        weapons = @('sprayer', 'sniper', 'mister', 'bucket', 'roller')
        projectile_types = @('spray', 'jet', 'rolling', 'mist', 'ball')
        surface_faces = @('top', 'bottom', 'left', 'right')
        inputs = 'Scripted pad-slot inputs at the real 60 Hz simulation step; no physical-device claim.'
        audio = 'Muted; this check establishes no listening acceptance.'
        checks = 'Actual four-player Level context at every resolution/palette; controlled matrices submit four render views at the actual gameplay camera scale. Four flying builder projectile kinds, both team colours, cardinal and diagonal velocities, birth and aged frame; raster bounds and repeated const draws. Six builder projectile kinds contact real StructurePaintable objects on all four faces. At 720p, the umbrella adds two- and four-pane checks for every flying pellet, mirrored intact, cracked and broken canopy silhouettes, world culling, opening grey and Reduce effects. Friendly repaint restarts pixels without stealing credit; enemy repaint immediately equals fresh-team tint; wet impact settles; mixed adjacent friendly/enemy paint. Wall runoff adds native-scale one/four-view matrices in all palettes/resolutions, early/late moving frames and live Reduce effects baseline subtraction. Every changed runoff raster sample is checked against independent same-team exposed wall rectangles excluding the inward keyline, neutral/enemy paint and fractional occlusion; bounded narrow fragments, corner contacts, const redraw, unchanged paint credit and hidden aging/retirement. Representative playing-size crops, full matrices and scene captures; roller only represented by surface contact.'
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
    $source = Join-Path $PSScriptRoot 'probes/paint_fx_visual.cpp'
    $executable = Join-Path $run 'paint_fx_visual.exe'
    $responseFile = Join-Path $run 'compile.rsp'
    $arguments = @($probeBuild.CompileArguments)
    $arguments += @((ConvertTo-ProbeResponsePath $source), ('/Fe:' + (ConvertTo-ProbeResponsePath $executable)),
        ('/Fo:' + (ConvertTo-ProbeResponsePath (Join-Path $run 'paint_fx_visual.obj'))))
    $arguments += @($libraries | ForEach-Object { ConvertTo-ProbeResponsePath $_ })
    $arguments += $probeBuild.WindowsLibraries
    $arguments | Out-File -LiteralPath $responseFile -Encoding unicode
    Write-Host "Compile paint effects visual probe ($Preset)"
    Invoke-ProbeLogged -Command $cache.CMAKE_CXX_COMPILER -Arguments @("@$responseFile") `
        -LogPath (Join-Path $run 'compile.log')

    if ($CompileOnly) {
        $result.outcome = 'compiled'
        $result.diagnostic = 'Probe compiled; no window or GPU started and no paint-effect claim.'
    }
    else {
        $result.staged_content_hashes = @(
            'manifest.json', 'tuning.json', 'presentation.json', 'levels/movement_course.json',
            'textures/painter.png', 'textures/painter.json',
            'textures/weapon_paint.png', 'textures/weapon_paint.json',
            'textures/paint_fx.png', 'textures/paint_fx.json' |
            ForEach-Object {
                [ordered]@{ path = $_; sha256 = (Get-FileHash -LiteralPath (Join-Path $gameDirectory $_)).Hash }
            }
        )
        $env:PATH = "$gameDirectory;$previousPath"
        $env:LOCALAPPDATA = $profile
        $probeArguments = @((ConvertTo-ProbeResponsePath $gameDirectory), (ConvertTo-ProbeResponsePath $captures))
        if ($HostedSoftwareFunctional) { $probeArguments += '--hosted-software-functional' }
        $process = Start-Process -FilePath $executable -WindowStyle Hidden -PassThru `
            -WorkingDirectory $working -ArgumentList $probeArguments `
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
        $runLines = @(Get-Content -LiteralPath (Join-Path $run 'run.log'))
        $runLines | ForEach-Object { Write-Host $_ }
        $deviceLines = @($runLines | Where-Object { $_ -match '^DEVICE ' })
        $result.device_line = $deviceLines -join "`n"
        if ($process.ExitCode -ne 0) {
            Get-Content -LiteralPath (Join-Path $run 'run.err') | ForEach-Object { Write-Host $_ }
            throw "Visual probe exited with $($process.ExitCode)."
        }
        $expectedKind = if ($HostedSoftwareFunctional) { 'software' } else { 'hardware' }
        if ($deviceLines.Count -ne 1 -or $deviceLines[0] -notmatch "(?:^| )kind=$expectedKind(?: |$)") {
            throw 'The probe did not report one adapter matching the requested policy.'
        }
        $policyLines = @($runLines | Where-Object { $_ -match '^ADAPTER_POLICY ' })
        if ($policyLines.Count -ne 1 -or $policyLines[0] -cne "ADAPTER_POLICY $($result.adapter_policy)") {
            throw 'The probe did not report the requested adapter policy.'
        }
        Assert-CheckDiagnostics -Lines @(Get-Content -LiteralPath (Join-Path $run 'run.err')) `
            -AllowDebugAdapter:$debug -AllowSoftwareTestAdapter:$HostedSoftwareFunctional
        if (Test-Path -LiteralPath (Join-Path $profile 'ColourWars/save_data.json')) {
            throw 'The visual probe unexpectedly created a save.'
        }
        Write-ContactSheet -CaptureDirectory $captures
        $result.outcome = 'passed'
        $result.diagnostic = 'Paint effect builder/contact matrices, immediate repaint tint, paint credit, frozen draws, settled impacts and raster culling bounds passed. One/four-view wall runoff moves at native gameplay scale, obeys exact ownership/keyline/occlusion raster bounds, suppresses live with Reduce effects and retires while hidden. Contact sheets preserve playing size. Human art review, physical devices and listening acceptance remain separate.'
    }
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
    Write-Host "Paint effects evidence: $run"
    Pop-Location
}
if ($null -ne $failure) { throw $failure }
