# CI#6: the Release ZIP's packaging rules, runnable locally as well as in CI.
# Extracts the ZIP into -OutputDirectory (replacing only the
# ColourWars-windows-x64 folder this script extracts there) and refuses it
# when development files or unreviewed audio leaked in, a required file is
# missing, the bank differs from the accepted publication, the Debug-only
# developer console was linked, or the executable does not name its symbols
# as plain ColourWars.pdb (REL#7: the PDB is a CI artifact, never in the ZIP).
# It starts nothing; startup checks of the extracted game are check-startup.ps1's.
#
#   pwsh -File scripts/check-release-package.ps1            # after `--target package`
#   pwsh -File scripts/check-release-package.ps1 -Zip <zip> -OutputDirectory <dir>
[CmdletBinding()]
param(
    [string]$Zip,
    [string]$OutputDirectory,
    [switch]$RequireClean,
    [string]$ExpectedVersion,
    [string]$ExpectedCommit,
    [string]$ExpectedEnginePin
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot 'lib/check-path.ps1')
. (Join-Path $PSScriptRoot 'lib/release-package-path.ps1')

$repository = Split-Path -Parent $PSScriptRoot
if (-not $Zip) { $Zip = Get-ColourWarsReleasePackagePath $repository }
if (-not $OutputDirectory) { $OutputDirectory = Join-Path $repository 'out/validation/release-package' }
$zipPath = Resolve-CheckFileSystemPath $Zip
$destination = Resolve-CheckFileSystemPath $OutputDirectory
if (-not (Test-Path -LiteralPath $zipPath -PathType Leaf)) {
    throw "check-release-package: no Release ZIP at $zipPath; build the 'package' target first."
}

$package = Join-Path $destination 'ColourWars-windows-x64'
# Only this fixed child belongs to the extractor; prove that before cleanup.
$package = [IO.Path]::GetFullPath($package)
if ([IO.Path]::GetDirectoryName($package) -ine $destination.TrimEnd('\', '/')) {
    throw "check-release-package: extraction path escaped its output directory: $package"
}
if ((Test-Path -LiteralPath $package) -and
    ((Get-Item -LiteralPath $package -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
    throw "check-release-package: refusing a linked extraction directory: $package"
}
if (Test-Path -LiteralPath $package) { Remove-Item -LiteralPath $package -Recurse -Force }
$null = New-Item -ItemType Directory -Path $package -Force
Expand-Archive -LiteralPath $zipPath -DestinationPath $package
if (-not (Test-Path -LiteralPath (Join-Path $package 'ColourWars.exe') -PathType Leaf)) {
    throw 'check-release-package: the ZIP does not hold ColourWars.exe at its root.'
}
$checks = 0

# Check extracted runtime assets, notices and provenance using the same
# source paths and installed names as the packager.
& cmake "-DPACKAGE_DIR=$package" -P (Join-Path $repository 'cmake/check_packaged_assets.cmake')
if ($LASTEXITCODE -ne 0) { throw 'Packaged assets, notices or provenance failed validation.' }
$checks++

$manifest = Get-Content -LiteralPath (Join-Path $package 'manifest.json') -Raw -Encoding utf8 | ConvertFrom-Json
$allowedMusic = @{}
foreach ($group in $manifest.assets) {
    if ($group.kind -eq 'music') {
        foreach ($name in $group.names) {
            $allowedMusic[(Join-Path $package "music\$name.ogg")] = $true
        }
    }
}
$files = @(Get-ChildItem -LiteralPath $package -File -Recurse)
$leaked = @($files | Where-Object {
    $_.Extension -in '.wav', '.mp3', '.flac', '.pdb' -or $_.FullName -eq (Join-Path $package 'README.md') -or
    ($_.Extension -eq '.ogg' -and -not $allowedMusic.ContainsKey($_.FullName)) -or
    ($_.Extension -eq '.xwb' -and $_.FullName -ne (Join-Path $package 'sounds\paint_exe.xwb')) -or
    ($_.Extension -eq '.exe' -and $_.Name -ne 'ColourWars.exe')
})
if ($leaked.Count -gt 0) {
    throw "Development files or unreviewed audio leaked into the package: $(($leaked | ForEach-Object Name) -join ', ')"
}
$checks++

foreach ($required in 'SDL3.dll', 'msvcp140.dll',
    'vcruntime140.dll', 'vcruntime140_1.dll', 'build-info.txt') {
    if (-not (Test-Path -LiteralPath (Join-Path $package $required))) {
        throw "Package is missing $required"
    }
    $checks++
}

# Validate packaged build-info.txt fields. Strict clean/commit checks are opt-in
# via -RequireClean or -Expected* so local dirty dev packages stay inspectable.
$buildInfo = @{}
foreach ($line in Get-Content -LiteralPath (Join-Path $package 'build-info.txt')) {
    if ($line -match '^([^:]+): (.*)$') { $buildInfo[$Matches[1]] = $Matches[2] }
}
foreach ($pair in @(@('Configuration', 'Release'), @('Render', 'd3d11'), @('Audio', 'sdl3'))) {
    if (-not $buildInfo.ContainsKey($pair[0]) -or $buildInfo[$pair[0]] -cne $pair[1]) {
        $actual = if ($buildInfo.ContainsKey($pair[0])) { $buildInfo[$pair[0]] } else { '<missing>' }
        throw "Packaged build-info.txt $($pair[0]) is '$actual', expected '$($pair[1])'."
    }
    $checks++
}
if ($RequireClean -or $ExpectedVersion -or $ExpectedCommit -or $ExpectedEnginePin) {
    foreach ($key in 'Version', 'ColourWars', 'Labrador') {
        if (-not $buildInfo.ContainsKey($key) -or -not $buildInfo[$key]) {
            throw "Packaged build-info.txt is missing '$key'."
        }
        $value = $buildInfo[$key]
        if ($value -like '*-dirty*' -or $value -ceq 'source-archive') {
            throw "Packaged build-info.txt '$key' is not from a clean commit: '$value'."
        }
        $checks++
    }
    if ($ExpectedVersion -and $buildInfo['Version'] -cne $ExpectedVersion) {
        throw "Packaged build-info.txt Version is '$($buildInfo['Version'])', expected '$ExpectedVersion'."
    }
    if ($ExpectedCommit -and $buildInfo['ColourWars'] -cne $ExpectedCommit) {
        throw "Packaged build-info.txt ColourWars is '$($buildInfo['ColourWars'])', expected '$ExpectedCommit'."
    }
    if ($ExpectedEnginePin -and $buildInfo['Labrador'] -cne $ExpectedEnginePin) {
        throw "Packaged build-info.txt Labrador is '$($buildInfo['Labrador'])', expected '$ExpectedEnginePin'."
    }
}

$receipt = Get-Content -LiteralPath (Join-Path $repository 'scripts/audio/runtime-bank.json') -Raw -Encoding utf8 | ConvertFrom-Json
if ((Get-FileHash -LiteralPath (Join-Path $package 'sounds/paint_exe.xwb')).Hash -ine $receipt.sha256) {
    throw 'Packaged bank differs from the accepted publication'
}
$checks++
foreach ($stream in $receipt.music_streams) {
    $streamPath = Join-Path $package ("music/" + $stream.file)
    if (-not (Test-Path -LiteralPath $streamPath -PathType Leaf)) {
        throw "Packaged music stream missing: $($stream.file)"
    }
    if ((Get-FileHash -LiteralPath $streamPath).Hash -ine $stream.sha256) {
        throw "Packaged music stream differs from the accepted publication: $($stream.file)"
    }
    $checks++
}

# The developer console is Debug-only. Its polymorphic classes would leave
# MSVC RTTI names in the binary if any of it were linked. Keep this list
# aligned with scripts/acceptance/debug_console.cpp.
$exe = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $package 'ColourWars.exe')))
foreach ($name in '.?AVDebugConsoleState@@', '.?AVDebugRegistry@@', '.?AVLambdaCommand@@',
    '.?AVDebugMenuPage@@', '.?AVNumberVariable@@',
    '.?AVBot@@', '.?AVPaintBot@@', '.?AVBotDriver@@', '.?AVReplayRecorder@@',
    '.?AVReplayPlayer@@', '.?AVTuneTarget@@', '.?AVTuningTarget@@',
    '.?AVDebugBackgroundInput@@', '.?AVDebugWait@@', '.?AVUpdatesWait@@', '.?AVMatchWait@@',
    '.?AVTimelapseWait@@') {
    if ($exe.Contains($name)) { throw "Developer console code leaked into the package: $name" }
    $checks++
}
foreach ($token in 'script.background', 'COLOURWARS_SHADER_PLAYGROUND') {
    if ($exe.Contains($token)) { throw "Developer console marker leaked into the package: $token" }
    $checks++
}

# REL#7: the executable's CodeView record names ColourWars.pdb and no build
# path, so a debugger matches the CI artifact by name and signature alone.
function Get-PdbNames([byte[]]$Image) {
    $pe = [BitConverter]::ToInt32($Image, 0x3C)
    if ([BitConverter]::ToUInt32($Image, $pe) -ne 0x4550) { throw 'ColourWars.exe is not a PE image.' }
    $sections = [BitConverter]::ToUInt16($Image, $pe + 6)
    $optional = $pe + 24
    $optionalSize = [BitConverter]::ToUInt16($Image, $pe + 20)
    if ([BitConverter]::ToUInt16($Image, $optional) -ne 0x20B) { throw 'ColourWars.exe is not a PE32+ image.' }
    if ([BitConverter]::ToUInt32($Image, $optional + 108) -le 6) { return @() }
    $debugRva = [BitConverter]::ToUInt32($Image, $optional + 112 + 6 * 8)
    $debugSize = [BitConverter]::ToUInt32($Image, $optional + 112 + 6 * 8 + 4)
    if ($debugRva -eq 0) { return @() }
    $debugOffset = $null
    for ($index = 0; $index -lt $sections; $index++) {
        $section = $optional + $optionalSize + 40 * $index
        $address = [BitConverter]::ToUInt32($Image, $section + 12)
        $size = [Math]::Max([BitConverter]::ToUInt32($Image, $section + 8), [BitConverter]::ToUInt32($Image, $section + 16))
        if ($debugRva -ge $address -and $debugRva -lt $address + $size) {
            $debugOffset = [BitConverter]::ToUInt32($Image, $section + 20) + ($debugRva - $address)
        }
    }
    if ($null -eq $debugOffset) { throw 'ColourWars.exe has a debug directory outside its sections.' }
    $names = @()
    for ($entry = $debugOffset; $entry -lt $debugOffset + $debugSize; $entry += 28) {
        if ([BitConverter]::ToUInt32($Image, $entry + 12) -ne 2) { continue }
        $record = [BitConverter]::ToUInt32($Image, $entry + 24)
        if ([Text.Encoding]::ASCII.GetString($Image, $record, 4) -ne 'RSDS') { throw 'ColourWars.exe has a CodeView record that is not RSDS.' }
        $end = [Array]::IndexOf($Image, [byte]0, [int]($record + 24))
        $names += [Text.Encoding]::UTF8.GetString($Image, $record + 24, $end - $record - 24)
    }
    return $names
}
$pdbNames = @(Get-PdbNames ([IO.File]::ReadAllBytes((Join-Path $package 'ColourWars.exe'))))
if ($pdbNames.Count -ne 1 -or $pdbNames[0] -cne 'ColourWars.pdb') {
    throw "ColourWars.exe must name its symbols as ColourWars.pdb with no path; it names: $($pdbNames -join ', ')"
}
$checks++

Write-Host "check-release-package: $checks checks passed on $($files.Count) files; extracted to $package"
