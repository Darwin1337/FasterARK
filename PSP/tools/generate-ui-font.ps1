param(
    [Parameter(Mandatory)] [string] $Regular,
    [Parameter(Mandatory)] [string] $Bold,
    [string] $Output = (Join-Path $PSScriptRoot '../psp_ui_font.inc')
)
$ErrorActionPreference = 'Stop'

$collection = [System.Drawing.Text.PrivateFontCollection]::new()
$collection.AddFontFile((Resolve-Path -LiteralPath $Regular).Path)
$collection.AddFontFile((Resolve-Path -LiteralPath $Bold).Path)
$family = $collection.Families | Select-Object -First 1
$image = [System.Drawing.Bitmap]::new(72, 72)
$graphics = [System.Drawing.Graphics]::FromImage($image)
$graphics.PageUnit = [System.Drawing.GraphicsUnit]::Pixel
$graphics.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$format = [System.Drawing.StringFormat]::GenericTypographic
$format.FormatFlags = $format.FormatFlags -bor [System.Drawing.StringFormatFlags]::MeasureTrailingSpaces
$brush = [System.Drawing.Brushes]::White
$origin = [System.Drawing.PointF]::new(5, 0)
$source = [System.Collections.Generic.List[string]]::new()
$source.Add('/* Generated with tools/generate-ui-font.ps1 from Roboto Condensed 3.009.')
$source.Add(' * Copyright 2011 The Roboto Project Authors. See RobotoCondensed-OFL.txt. */')

$styles = [ordered]@{
    small = @(10, 'Regular')
    body = @(14, 'Regular')
    label = @(18, 'Bold')
    title = @(36, 'Bold')
}
foreach ($name in $styles.Keys) {
    $size, $weight = $styles[$name]
    $font = [System.Drawing.Font]::new($family, $size, $weight, [System.Drawing.GraphicsUnit]::Pixel)
    $glyphs = [System.Collections.Generic.List[string]]::new()
    $coverage = [System.Collections.Generic.List[byte]]::new()
    for ($code = 32; $code -le 126; $code++) {
        $letter = [string][char]$code
        $extent = $graphics.MeasureString($letter, $font, 72, $format)
        $advance = [Math]::Max(1, [Math]::Round($extent.Width))
        $graphics.Clear([System.Drawing.Color]::Black)
        $graphics.DrawString($letter, $font, $brush, $origin, $format)
        $sample = [byte[]]::new(72 * 72)
        $left = 72; $top = 72; $right = -1; $bottom = -1
        for ($y = 0; $y -lt [Math]::Ceiling($font.GetHeight($graphics)) + 4; $y++) {
            for ($x = 0; $x -lt $advance + 12; $x++) {
                $value = $image.GetPixel($x, $y).R -shr 4
                $sample[$y * 72 + $x] = $value
                if (!$value) { continue }
                $left = [Math]::Min($left, $x)
                $right = [Math]::Max($right, $x)
                $top = [Math]::Min($top, $y)
                $bottom = [Math]::Max($bottom, $y)
            }
        }
        if ($right -lt $left) {
            $glyphs.Add("    {$($coverage.Count), $advance, 0, 0, 0, 0},")
            continue
        }
        $width = $right - $left + 1
        $height = $bottom - $top + 1
        $glyphs.Add("    {$($coverage.Count), $advance, $width, $height, $($left - $origin.X), $top},")
        $pending = 0
        $half = $false
        for ($y = $top; $y -le $bottom; $y++) {
            for ($x = $left; $x -le $right; $x++) {
                $value = $sample[$y * 72 + $x]
                if ($half) { $coverage.Add([byte]($pending -bor ($value -shl 4))) }
                else { $pending = $value }
                $half = !$half
            }
        }
        if ($half) { $coverage.Add($pending) }
    }
    if ($coverage.Count -gt [uint16]::MaxValue) { throw "The $name font exceeds the glyph offset range." }
    $source.Add("static const Glyph ${name}Glyphs[] = {")
    $source.AddRange($glyphs)
    $source.Add('};')
    $source.Add("static const uint8_t ${name}Coverage[] = {")
    for ($index = 0; $index -lt $coverage.Count; $index += 20) {
        $count = [Math]::Min(20, $coverage.Count - $index)
        $bytes = $coverage.GetRange($index, $count) | ForEach-Object { '0x{0:x2}' -f $_ }
        $source.Add('    ' + ($bytes -join ', ') + ',')
    }
    $source.Add('};')
    $font.Dispose()
}
$source.Add('static const Font fonts[] = {')
foreach ($name in $styles.Keys) { $source.Add("    {${name}Glyphs, ${name}Coverage},") }
$source.Add('};')
[IO.File]::WriteAllText($Output, ($source -join "`n") + "`n")
$format.Dispose()
$graphics.Dispose()
$image.Dispose()
$collection.Dispose()
