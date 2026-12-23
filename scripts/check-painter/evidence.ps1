# Shared evidence contracts. JSON key sets, CSV column names, canonical PPM
# headers and Save log lines use ordinal case; numbers use the invariant culture.
function Assert-PainterPpm {
    param([string] $Path, [int] $Width, [int] $Height, $Header, [byte[]] $Bytes,
        [switch] $PassThru)
    if ($null -eq $Bytes) { $Bytes = [IO.File]::ReadAllBytes($Path) }
    if ($null -ne $Header) {
        $expected = if ($Header -is [byte[]]) { [Text.Encoding]::ASCII.GetString($Header) } else { [string]$Header }
        if ($expected -cnotmatch '^P6\n([1-9][0-9]*) ([1-9][0-9]*)\n255\n$') { throw 'Invalid expected painter PPM header.' }
        $Width = [int]$Matches[1]; $Height = [int]$Matches[2]
    }
    $prefix = [Text.Encoding]::ASCII.GetString($Bytes, 0, [Math]::Min(64, $Bytes.Length))
    if ($prefix -cnotmatch '^P6\n([1-9][0-9]*) ([1-9][0-9]*)\n255\n') { throw "Noncanonical painter PPM header: $Path" }
    $actualWidth = [int]$Matches[1]; $actualHeight = [int]$Matches[2]
    $headerLength = $Matches[0].Length
    if (($Width -gt 0 -and $actualWidth -ne $Width) -or ($Height -gt 0 -and $actualHeight -ne $Height) -or
        $Bytes.LongLength -ne $headerLength + [long]$actualWidth * $actualHeight * 3) {
        throw "Painter PPM dimensions or complete RGB payload differ: $Path"
    }
    if ($PassThru) { return [pscustomobject]@{ width=$actualWidth; height=$actualHeight; header_length=$headerLength; bytes=$Bytes } }
}

function ConvertTo-PainterFinite {
    param($Value, [string] $Label = 'metric')
    $number = 0.0
    if (-not [double]::TryParse([string]$Value, [Globalization.NumberStyles]::Float,
        [Globalization.CultureInfo]::InvariantCulture, [ref]$number) -or
        [double]::IsNaN($number) -or [double]::IsInfinity($number)) { throw "Invalid finite painter number: $Label" }
    return $number
}

function Assert-PainterKeys {
    param($Object, [string[]] $Expected, [string] $Scope)
    if (-not (Test-PainterKeys $Object $Expected)) { throw "Painter exact key set differs: $Scope" }
}

function Test-PainterKeys {
    param($Object, [string[]] $Expected)
    if ($Object -isnot [pscustomobject]) { return $false }
    [string[]] $actual = @($Object.PSObject.Properties.Name)
    [string[]] $wanted = @($Expected)
    if ($actual.Count -ne $wanted.Count) { return $false }
    [Array]::Sort($actual, [StringComparer]::Ordinal)
    [Array]::Sort($wanted, [StringComparer]::Ordinal)
    for ($index = 0; $index -lt $actual.Count; ++$index) {
        if (-not [string]::Equals($actual[$index], $wanted[$index], [StringComparison]::Ordinal)) { return $false }
    }
    return $true
}

function Assert-PainterCsvColumns {
    param([object[]] $Rows, [string[]] $Expected, [int] $Count = -1, [string] $Scope)
    if (($Count -ge 0 -and $Rows.Count -ne $Count) -or
        -not (Test-PainterCsvColumns $Rows $Expected)) { throw "Painter CSV shape differs: $Scope" }
}

function Test-PainterCsvColumns {
    param([object[]] $Rows, [string[]] $Expected)
    if ($Rows.Count -eq 0) { return $false }
    foreach ($row in $Rows) {
        [string[]] $actual = @($row.PSObject.Properties.Name)
        if ($actual.Count -ne $Expected.Count) { return $false }
        for ($index = 0; $index -lt $actual.Count; ++$index) {
            if (-not [string]::Equals($actual[$index], $Expected[$index], [StringComparison]::Ordinal)) { return $false }
        }
    }
    return $true
}

function Assert-PainterFlags {
    param($Row, [string[]] $Flags)
    foreach ($flag in $Flags) { if ($Row.$flag -cne 'true') { throw "Painter CSV flag differs: $flag" } }
}

function ConvertTo-PainterCsvInteger {
    param($Value, [string] $Label)
    $number = 0L
    if ([string]$Value -cnotmatch '^(0|[1-9][0-9]*)$' -or
        -not [long]::TryParse([string]$Value, [Globalization.NumberStyles]::None,
            [Globalization.CultureInfo]::InvariantCulture, [ref]$number)) { throw "Painter canonical CSV integer differs: $Label" }
    return $number
}

function ConvertTo-PainterInteger {
    param($Value, [string] $Label, [long] $Minimum = 0, [long] $Maximum = [int]::MaxValue)
    $number = 0L
    if (-not [long]::TryParse([string]$Value, [Globalization.NumberStyles]::Integer,
        [Globalization.CultureInfo]::InvariantCulture, [ref]$number) -or
        $number -lt $Minimum -or $number -gt $Maximum) { throw "Painter integer is invalid or out of bounds: $Label" }
    return $number
}

function Get-PainterCsvInteger {
    param($Row, [string] $Key)
    return ConvertTo-PainterCsvInteger $Row.$Key $Key
}

function Assert-PainterInteger {
    param($Object, [string] $Key, [long] $Expected)
    $value = $Object.$Key
    if (($value -isnot [int] -and $value -isnot [long]) -or $value -ne $Expected) { throw "Painter exact integer differs: $Key" }
}

function Get-PainterSaveCounts {
    param([string] $RunDirectory)
    $lines = @(Get-Content -LiteralPath (Join-Path $RunDirectory 'run.log'))
    return [pscustomobject]@{
        calls = @($lines | Where-Object { $_ -cmatch 'Saving\.\.\.$' }).Count
        successes = @($lines | Where-Object { $_ -ceq 'Save was successful.' }).Count
    }
}

function Get-PainterSavePath {
    param([string] $ProfileDirectory)
    return Join-Path $ProfileDirectory 'ColourWars/save_data.json'
}

# Return an owned bitmap; the caller disposes it after its page composition.
function ConvertFrom-PainterPpm {
    param([string] $Path)
    $ppm = Assert-PainterPpm -Path $Path -PassThru
    $width = $ppm.width
    $height = $ppm.height
    $bytes = $ppm.bytes
    $bitmap = [Drawing.Bitmap]::new($width, $height, [Drawing.Imaging.PixelFormat]::Format24bppRgb)
    try {
        $data = $bitmap.LockBits([Drawing.Rectangle]::new(0, 0, $width, $height),
            [Drawing.Imaging.ImageLockMode]::WriteOnly, [Drawing.Imaging.PixelFormat]::Format24bppRgb)
        try {
            $pixels = [byte[]]::new($data.Stride * $height)
            $source = $ppm.header_length
            for ($y = 0; $y -lt $height; ++$y) {
                for ($x = 0; $x -lt $width; ++$x) {
                    $destination = $y * $data.Stride + $x * 3
                    $pixels[$destination] = $bytes[$source + 2]
                    $pixels[$destination + 1] = $bytes[$source + 1]
                    $pixels[$destination + 2] = $bytes[$source]
                    $source += 3
                }
            }
            [Runtime.InteropServices.Marshal]::Copy($pixels, 0, $data.Scan0, $pixels.Length)
        }
        finally { $bitmap.UnlockBits($data) }
        $bitmap.Save([IO.Path]::ChangeExtension($Path, '.png'), [Drawing.Imaging.ImageFormat]::Png)
        return $bitmap
    }
    catch { $bitmap.Dispose(); throw }
}

function Assert-PainterPngMatchesPpm {
    param(
        [Parameter(Mandatory)][string] $PpmPath,
        [Parameter(Mandatory)][string] $PngPath,
        [Parameter(Mandatory)][int] $ExpectedWidth,
        [Parameter(Mandatory)][int] $ExpectedHeight,
        [Parameter(Mandatory)][string] $ExpectedPpmSha256,
        [Parameter(Mandatory)][string] $ExpectedRgbSha256,
        [Parameter(Mandatory)][string] $Label,
        [int] $PpmHeaderBytes = 0
    )
    if (-not (Test-Path -LiteralPath $PpmPath -PathType Leaf)) {
        throw "$Label PPM changed between initial validation and PNG completion"
    }
    $ppmBytes = [IO.File]::ReadAllBytes($PpmPath)
    if ((Get-PainterSha256 $ppmBytes) -cne $ExpectedPpmSha256) {
        throw "$Label PPM changed before PNG decode"
    }
    if (-not (Test-Path -LiteralPath $PngPath -PathType Leaf)) {
        throw "$Label PNG missing"
    }
    $bytes = [IO.File]::ReadAllBytes($PngPath)
    $signature = @(137, 80, 78, 71, 13, 10, 26, 10)
    if ($bytes.Length -lt 33) { throw "$Label PNG header truncated" }
    for ($index = 0; $index -lt 8; ++$index) {
        if ($bytes[$index] -ne $signature[$index]) { throw "$Label PNG signature differs" }
    }
    if (($bytes[8..11] -join ',') -cne '0,0,0,13' -or
        [Text.Encoding]::ASCII.GetString($bytes, 12, 4) -cne 'IHDR') {
        throw "$Label PNG initial IHDR differs"
    }
    $width = 0L; $height = 0L
    for ($index = 0; $index -lt 4; ++$index) {
        $width = $width * 256 + $bytes[16 + $index]
        $height = $height * 256 + $bytes[20 + $index]
    }
    if ($width -ne $ExpectedWidth -or $height -ne $ExpectedHeight -or
        $bytes[24] -ne 8 -or $bytes[25] -notin @(2, 6) -or
        $bytes[26] -ne 0 -or $bytes[27] -ne 0 -or $bytes[28] -notin @(0, 1)) {
        throw "$Label PNG native dimensions/8bit RGB-RGBA IHDR differs"
    }
    $pixels = $ExpectedWidth * $ExpectedHeight
    $rgbLength = $pixels * 3
    $headerBytes = if ($PpmHeaderBytes -gt 0) { $PpmHeaderBytes } else { $ppmBytes.Length - $rgbLength }
    if ($headerBytes -le 0 -or $ppmBytes.Length -ne $headerBytes + $rgbLength) {
        throw "$Label PPM payload size differs from expected header and RGB bytes"
    }
    try { $bitmap = [Drawing.Bitmap]::new($PngPath) } catch { throw "$Label PNG decode failed" }
    try {
        if ($bitmap.Width -ne $ExpectedWidth -or $bitmap.Height -ne $ExpectedHeight) {
            throw "$Label decoded PNG native dimensions differ"
        }
        $rgb = [byte[]]::new($rgbLength)
        for ($y = 0; $y -lt $ExpectedHeight; ++$y) {
            for ($x = 0; $x -lt $ExpectedWidth; ++$x) {
                $pixel = $bitmap.GetPixel($x, $y)
                if ($pixel.A -ne 255) { throw "$Label decoded PNG alpha is not opaque" }
                $at = ($y * $ExpectedWidth + $x) * 3
                $rgb[$at] = $pixel.R
                $rgb[$at + 1] = $pixel.G
                $rgb[$at + 2] = $pixel.B
            }
        }
    }
    finally { $bitmap.Dispose() }
    for ($index = 0; $index -lt $rgbLength; ++$index) {
        if ($rgb[$index] -ne $ppmBytes[$headerBytes + $index]) {
            throw "$Label decoded PNG RGB differs from retained PPM"
        }
    }
    $digest = Get-PainterSha256 $rgb
    if ($digest -cne $ExpectedRgbSha256) {
        throw "$Label decoded PNG RGB fingerprint differs"
    }
    return [ordered]@{
        name = [IO.Path]::GetFileName($PngPath)
        width = $ExpectedWidth
        height = $ExpectedHeight
        pixels = $pixels
        bit_depth = [int]$bytes[24]
        colour_type = [int]$bytes[25]
        png_bytes = $bytes.Length
        png_sha256 = (Get-PainterSha256 $bytes)
        ppm_sha256 = $ExpectedPpmSha256
        decoded_rgb_sha256 = $digest
        decoded_rgb_matches_ppm = $true
        alpha_opaque = $true
    }
}

function Complete-PainterPngEvidence {
    param(
        [Parameter(Mandatory)][string] $Directory,
        [Parameter(Mandatory)] $Context,
        [Parameter(Mandatory)][string] $PngFilter,
        [Parameter(Mandatory)][string] $Label,
        [int] $ExpectedCount = -1,
        [int] $Width = 0,
        [int] $Height = 0,
        [int] $PpmHeaderBytes = 0,
        [string] $DigestProperty = 'rgb_payload_sha256',
        [switch] $WriteMetadata,
        $Scope = $null,
        [scriptblock] $ExtraFields = $null
    )
    if ($null -eq $Context -or
        ![StringComparer]::OrdinalIgnoreCase.Equals([IO.Path]::GetFullPath($Directory), $Context.directory)) {
        throw "$Label PNG completion directory differs from initial verified evidence"
    }
    foreach ($inputFile in $Context.inputs) {
        if (!(Test-Path -LiteralPath $inputFile.path -PathType Leaf) -or
            (Get-FileHash -LiteralPath $inputFile.path).Hash -cne $inputFile.sha256) {
            throw "$Label verified input changed before PNG completion"
        }
    }
    $pngs = @(Get-ChildItem -LiteralPath $Directory -Filter $PngFilter -File | Sort-Object Name)
    $expected = @($Context.ppms | ForEach-Object { [IO.Path]::ChangeExtension($_.name, '.png') })
    $wantedCount = if ($ExpectedCount -ge 0) { $ExpectedCount } else { $expected.Count }
    if ($pngs.Count -ne $wantedCount -or
        (($pngs.Name | Sort-Object) -join '|') -cne (($expected | Sort-Object) -join '|')) {
        throw "$Label exact PNG inventory differs"
    }
    Add-Type -AssemblyName System.Drawing
    $evidence = @(foreach ($ppm in $Context.ppms) {
        $ppmPath = Join-Path $Directory $ppm.name
        $pngPath = [IO.Path]::ChangeExtension($ppmPath, '.png')
        $itemWidth = if ($Width -gt 0) { $Width } else { [int]$ppm.width }
        $itemHeight = if ($Height -gt 0) { $Height } else { [int]$ppm.height }
        $itemHeader = if ($PpmHeaderBytes -gt 0) {
            $PpmHeaderBytes
        } elseif ($ppm -is [Collections.IDictionary] -and $ppm.Contains('header_bytes')) {
            [int]$ppm.header_bytes
        } elseif ($ppm.PSObject.Properties.Match('header_bytes').Count -gt 0) {
            [int]$ppm.header_bytes
        } else {
            0
        }
        $expectedDigest = [string]$ppm.$DigestProperty
        $checked = Assert-PainterPngMatchesPpm -PpmPath $ppmPath -PngPath $pngPath `
            -ExpectedWidth $itemWidth -ExpectedHeight $itemHeight `
            -ExpectedPpmSha256 $ppm.sha256 -ExpectedRgbSha256 $expectedDigest `
            -Label $Label -PpmHeaderBytes $itemHeader
        if ($WriteMetadata) {
            $itemScope = if ($Scope -is [scriptblock]) { & $Scope $ppm } else { $Scope }
            $metadata = [ordered]@{
                name = $checked.name
                source_ppm = $ppm.name
                scope = $itemScope
                width = $checked.width
                height = $checked.height
                pixels = $checked.pixels
                bit_depth = $checked.bit_depth
                colour_type = $checked.colour_type
                ppm_sha256 = $checked.ppm_sha256
                png_sha256 = $checked.png_sha256
                decoded_rgb_sha256 = $checked.decoded_rgb_sha256
                decoded_rgb_matches_ppm = $true
                alpha_opaque = $true
            }
            if ($null -ne $ExtraFields) {
                $extras = & $ExtraFields $ppm
                if ($extras -is [Collections.IDictionary]) {
                    foreach ($extraKey in $extras.Keys) { $metadata[$extraKey] = $extras[$extraKey] }
                }
            }
            $metadata | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$pngPath.metadata.json" -Encoding utf8
            $metadata
        } else {
            $entry = [ordered]@{
                name = $checked.name
                width = $checked.width
                height = $checked.height
                pixels = $checked.pixels
                bit_depth = $checked.bit_depth
                colour_type = $checked.colour_type
                png_bytes = $checked.png_bytes
                png_sha256 = $checked.png_sha256
                ppm_sha256 = $checked.ppm_sha256
                decoded_rgb_sha256 = $checked.decoded_rgb_sha256
                decoded_rgb_matches_ppm = $true
                alpha_opaque = $true
            }
            if ($null -ne $ExtraFields) {
                $extras = & $ExtraFields $ppm
                if ($extras -is [Collections.IDictionary]) {
                    foreach ($extraKey in $extras.Keys) { $entry[$extraKey] = $extras[$extraKey] }
                }
            }
            $entry
        }
    })
    return $evidence
}
