# CI#6: run vcvars64.bat once per job and hand the variables it sets to every
# later step through GITHUB_ENV, so no step has to call it again. Locally,
# -EnvironmentFile <file> writes the same NAME=value lines to a scratch file.
[CmdletBinding()]
param(
    [string]$EnvironmentFile = $env:GITHUB_ENV
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if (-not $EnvironmentFile) { throw 'export-msvc-environment: GITHUB_ENV is not set; pass -EnvironmentFile.' }

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$install = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if ($LASTEXITCODE -ne 0 -or -not $install) { throw 'export-msvc-environment: vswhere found no Visual Studio with the x64 C++ tools.' }
$vcvars = Join-Path $install 'VC\Auxiliary\Build\vcvars64.bat'

# Resolve relative -EnvironmentFile against PowerShell's FileSystem location.
$providerInfo = $null
$driveInfo = $null
$resolvedEnvironmentFile = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath(
    $EnvironmentFile, [ref]$providerInfo, [ref]$driveInfo)
if ($null -eq $providerInfo -or $providerInfo.Name -ne 'FileSystem') {
    throw 'export-msvc-environment: -EnvironmentFile must use the FileSystem provider.'
}
$resolvedEnvironmentFile = [IO.Path]::GetFullPath($resolvedEnvironmentFile)

# A UTF-8 batch file with chcp 65001 avoids ASCII replacement and OEM mojibake
# on non-ASCII Visual Studio or profile paths.
$batch = Join-Path ([IO.Path]::GetTempPath()) "export-msvc-environment-$PID.cmd"
$utf8NoBom = [Text.UTF8Encoding]::new($false)
$batchText = "@chcp 65001 >nul`r`n@call `"$vcvars`" >nul`r`n@if errorlevel 1 exit /b 1`r`n@set`r`n"
[IO.File]::WriteAllText($batch, $batchText, $utf8NoBom)
$previousOutputEncoding = [Console]::OutputEncoding
try {
    [Console]::OutputEncoding = $utf8NoBom
    $lines = @(& cmd.exe /d /c $batch)
    if ($LASTEXITCODE -ne 0) { throw "export-msvc-environment: vcvars64.bat failed with exit code $LASTEXITCODE." }
}
finally {
    [Console]::OutputEncoding = $previousOutputEncoding
    Remove-Item -LiteralPath $batch -ErrorAction SilentlyContinue
}

# Only what vcvars64 added or changed; PowerShell hashtables ignore case, as
# Windows variable names do. Validate INCLUDE against raw output so running
# inside an already-initialized Developer shell still succeeds.
$before = @{}
foreach ($variable in Get-ChildItem env:) { $before[$variable.Name] = $variable.Value }
$hasInclude = $false
$exported = @()
foreach ($line in $lines) {
    $at = $line.IndexOf('=')
    if ($at -le 0) { continue }
    $name = $line.Substring(0, $at)
    $value = $line.Substring($at + 1)
    if ($name -ieq 'INCLUDE' -and $value) { $hasInclude = $true }
    if ($before.ContainsKey($name) -and $before[$name] -ceq $value) { continue }
    $exported += "$name=$value"
}
if (-not $hasInclude) {
    throw 'export-msvc-environment: vcvars64.bat set no INCLUDE; the MSVC environment is incomplete.'
}
[IO.File]::AppendAllLines($resolvedEnvironmentFile, [string[]]$exported, $utf8NoBom)
Write-Host "export-msvc-environment: $($exported.Count) variables from $vcvars"
