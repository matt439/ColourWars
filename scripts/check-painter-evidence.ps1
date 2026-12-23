# CPU-only qualification of the shared painter evidence contracts.
[CmdletBinding()]
param([string] $OutputDirectory)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot 'lib/check-path.ps1')
. (Join-Path $PSScriptRoot 'check-painter/hash.ps1')
. (Join-Path $PSScriptRoot 'check-painter/evidence.ps1')
if (-not $OutputDirectory) { $OutputDirectory = Join-Path $PSScriptRoot '../out/validation/painter-evidence' }
$scratch = Join-Path (Resolve-CheckFileSystemPath $OutputDirectory) ([Guid]::NewGuid().ToString('N'))
$null = New-Item -ItemType Directory -Path $scratch -Force
function Require-Evidence([bool] $Condition, [string] $Message) { if (-not $Condition) { throw $Message } }
function Reject-Evidence([scriptblock] $Action) {
    $rejected = $false
    try { & $Action } catch { $rejected = $true }
    Require-Evidence $rejected 'Malformed painter evidence was accepted.'
}
$path = Join-Path $scratch 'sample.ppm'
$header = [Text.Encoding]::ASCII.GetBytes("P6`n2 1`n255`n")
$bytes = [byte[]]@($header + [byte[]]@(255,0,0,0,255,128))
[IO.File]::WriteAllBytes($path, $bytes)
Assert-PainterPpm -Path $path -Width 2 -Height 1
Reject-Evidence { Assert-PainterPpm -Bytes $bytes[0..($bytes.Length-2)] -Width 2 -Height 1 }
Reject-Evidence { Assert-PainterPpm -Bytes ([byte[]]@($bytes + 0)) -Width 2 -Height 1 }
Reject-Evidence { Assert-PainterPpm -Bytes $bytes -Width 1 -Height 2 }
$lowercase = [byte[]]$bytes.Clone(); $lowercase[0] = [byte][char]'p'
Reject-Evidence { Assert-PainterPpm -Bytes $lowercase }
Reject-Evidence { Assert-PainterPpm -Bytes ([Text.Encoding]::ASCII.GetBytes("P6`r`n2 1`r`n255`r`n123456")) }
$priorCulture = [Globalization.CultureInfo]::CurrentCulture
try {
    [Globalization.CultureInfo]::CurrentCulture = [Globalization.CultureInfo]::GetCultureInfo('de-DE')
    Require-Evidence ((ConvertTo-PainterFinite '1.25' 'fixture') -eq 1.25) 'Painter metric followed caller culture.'
    foreach ($invalid in @('NaN','Infinity','1,25','junk','')) { Reject-Evidence { ConvertTo-PainterFinite $invalid } }
}
finally { [Globalization.CultureInfo]::CurrentCulture = $priorCulture }
Assert-PainterKeys ([pscustomobject]@{alpha=1;beta=2}) @('beta','alpha') 'fixture'
Reject-Evidence { Assert-PainterKeys ([pscustomobject]@{Alpha=1;beta=2}) @('alpha','beta') 'fixture' }
Reject-Evidence { Assert-PainterKeys ([pscustomobject]@{alpha=1}) @('alpha','beta') 'fixture' }
Reject-Evidence { Assert-PainterKeys ([pscustomobject]@{'alpha|beta'=1}) @('alpha','beta') 'fixture' }
$rows = @([pscustomobject]@{state='baseline';ok='true'})
Assert-PainterCsvColumns $rows @('state','ok') 1 'fixture'
Assert-PainterFlags $rows[0] @('ok')
Reject-Evidence { Assert-PainterCsvColumns $rows @('ok','state') 1 'fixture' }
Reject-Evidence { Assert-PainterCsvColumns @([pscustomobject]@{'state|ok'='x'}) @('state','ok') 1 'fixture' }
Reject-Evidence { Assert-PainterCsvColumns @($rows[0], [pscustomobject]@{State='baseline';ok='true'}) @('state','ok') 2 'fixture' }
Reject-Evidence { Assert-PainterFlags ([pscustomobject]@{ok='True'}) @('ok') }
Require-Evidence ((ConvertTo-PainterCsvInteger '12') -eq 12) 'Painter canonical count changed.'
foreach ($invalid in @('-1','01','1.0','+1','9223372036854775808')) { Reject-Evidence { ConvertTo-PainterCsvInteger $invalid } }
Assert-PainterInteger ([pscustomobject]@{count=2}) count 2
Reject-Evidence { Assert-PainterInteger ([pscustomobject]@{count=2.0}) count 2 }
[IO.File]::WriteAllLines((Join-Path $scratch 'run.log'), @('Saving...','Save was successful.','saving...','Save was successful. extra'))
$counts = Get-PainterSaveCounts $scratch
Require-Evidence ($counts.calls -eq 1 -and $counts.successes -eq 1) 'Save log counts changed their exact case or boundaries.'
Require-Evidence ((Get-PainterSavePath $scratch) -eq (Join-Path $scratch 'ColourWars/save_data.json')) 'Painter private save path changed.'
Add-Type -AssemblyName System.Drawing
$bitmap = ConvertFrom-PainterPpm $path
try {
    Require-Evidence ($bitmap.Width -eq 2 -and $bitmap.Height -eq 1 -and
        $bitmap.GetPixel(0,0).ToArgb() -eq [Drawing.Color]::FromArgb(255,0,0).ToArgb() -and
        $bitmap.GetPixel(1,0).ToArgb() -eq [Drawing.Color]::FromArgb(0,255,128).ToArgb()) 'PPM conversion changed RGB order or native dimensions.'
}
finally { $bitmap.Dispose() }
$decoded = [Drawing.Bitmap]::new([IO.Path]::ChangeExtension($path, '.png'))
try { Require-Evidence ($decoded.GetPixel(1,0).G -eq 255 -and $decoded.GetPixel(1,0).B -eq 128) 'Saved PNG changed native RGB.' }
finally { $decoded.Dispose() }
$pngPath = [IO.Path]::ChangeExtension($path, '.png')
$rgbPayload = [byte[]]@(255,0,0,0,255,128)
$ppmSha = Get-PainterSha256 $bytes
$rgbSha = Get-PainterSha256 $rgbPayload
$matched = Assert-PainterPngMatchesPpm -PpmPath $path -PngPath $pngPath -ExpectedWidth 2 -ExpectedHeight 1 `
    -ExpectedPpmSha256 $ppmSha -ExpectedRgbSha256 $rgbSha -Label 'Fixture' -PpmHeaderBytes $header.Length
Require-Evidence ($matched.decoded_rgb_matches_ppm -and $matched.alpha_opaque -and $matched.pixels -eq 2 -and
    $matched.decoded_rgb_sha256 -ceq $rgbSha) 'Valid PNG/PPM parity check failed.'
$pngContext = [ordered]@{
    directory = [IO.Path]::GetFullPath($scratch)
    inputs = @([ordered]@{ path = $path; sha256 = (Get-FileHash -LiteralPath $path).Hash })
    ppms = @([ordered]@{ name = 'sample.ppm'; width = 2; height = 1; header_bytes = $header.Length; sha256 = $ppmSha; rgb_payload_sha256 = $rgbSha })
}
$completed = @(Complete-PainterPngEvidence -Directory $scratch -Context $pngContext -PngFilter 'sample*.png' `
    -Label 'Fixture' -ExpectedCount 1 -WriteMetadata -Scope 'unit-test')
Require-Evidence ($completed.Count -eq 1 -and $completed[0].scope -ceq 'unit-test' -and
    (Test-Path -LiteralPath "$pngPath.metadata.json" -PathType Leaf)) 'Complete-PainterPngEvidence did not emit metadata.'
$truncatedPng = Join-Path $scratch 'truncated.png'
[IO.File]::WriteAllBytes($truncatedPng, [byte[]]@(137,80,78,71))
Reject-Evidence { Assert-PainterPngMatchesPpm -PpmPath $path -PngPath $truncatedPng -ExpectedWidth 2 -ExpectedHeight 1 -ExpectedPpmSha256 $ppmSha -ExpectedRgbSha256 $rgbSha -Label 'Fixture' }
$badSigPng = Join-Path $scratch 'badsig.png'
$pngBytes = [IO.File]::ReadAllBytes($pngPath); $badSigBytes = [byte[]]$pngBytes.Clone(); $badSigBytes[0] = 0
[IO.File]::WriteAllBytes($badSigPng, $badSigBytes)
Reject-Evidence { Assert-PainterPngMatchesPpm -PpmPath $path -PngPath $badSigPng -ExpectedWidth 2 -ExpectedHeight 1 -ExpectedPpmSha256 $ppmSha -ExpectedRgbSha256 $rgbSha -Label 'Fixture' }
Reject-Evidence { Assert-PainterPngMatchesPpm -PpmPath $path -PngPath $pngPath -ExpectedWidth 1 -ExpectedHeight 2 -ExpectedPpmSha256 $ppmSha -ExpectedRgbSha256 $rgbSha -Label 'Fixture' }
Reject-Evidence { Assert-PainterPngMatchesPpm -PpmPath $path -PngPath $pngPath -ExpectedWidth 2 -ExpectedHeight 1 -ExpectedPpmSha256 ('0' * 64) -ExpectedRgbSha256 $rgbSha -Label 'Fixture' }
Reject-Evidence { Assert-PainterPngMatchesPpm -PpmPath $path -PngPath $pngPath -ExpectedWidth 2 -ExpectedHeight 1 -ExpectedPpmSha256 $ppmSha -ExpectedRgbSha256 ('0' * 64) -Label 'Fixture' }
Reject-Evidence { Complete-PainterPngEvidence -Directory $scratch -Context $pngContext -PngFilter 'sample*.png' -Label 'Fixture' -ExpectedCount 2 }
Write-Host "PASS painter evidence contracts; scratch: $scratch"
