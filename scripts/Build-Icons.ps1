# Gera os icones do WAPhone (wap\res\*.ico) a partir de wap\res\logo-w.png
# (o "W" da marca WAP). Rode de novo se a logo mudar.

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$root = Split-Path -Parent $PSScriptRoot
$res = Join-Path $root "wap\res"
$logo = [System.Drawing.Bitmap]::FromFile((Join-Path $res "logo-w.png"))

# Recorte justo em volta do W (o PNG original tem 512x512 com margem).
$crop = New-Object System.Drawing.Rectangle 50, 130, 414, 230

function New-Tile([int]$size, [bool]$grey) {
    $bmp = New-Object System.Drawing.Bitmap $size, $size, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = "AntiAlias"
    $g.InterpolationMode = "HighQualityBicubic"
    $g.PixelOffsetMode = "HighQuality"
    $g.Clear([System.Drawing.Color]::Transparent)

    $r = [Math]::Max(2, [int]($size * 0.22))
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = 2 * $r
    $w = $size - 1
    $path.AddArc(0, 0, $d, $d, 180, 90)
    $path.AddArc($w - $d, 0, $d, $d, 270, 90)
    $path.AddArc($w - $d, $w - $d, $d, $d, 0, 90)
    $path.AddArc(0, $w - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    $g.FillPath([System.Drawing.Brushes]::White, $path)

    $pad = [Math]::Max(1, [int]($size * 0.08))
    $tw = $size - 2 * $pad
    $th = [int]($tw * $crop.Height / $crop.Width)
    $dest = New-Object System.Drawing.Rectangle $pad, ([int](($size - $th) / 2)), $tw, $th
    $attr = New-Object System.Drawing.Imaging.ImageAttributes
    if ($grey) {
        $m = New-Object System.Drawing.Imaging.ColorMatrix
        $m.Matrix00 = 0.30; $m.Matrix01 = 0.30; $m.Matrix02 = 0.30
        $m.Matrix10 = 0.59; $m.Matrix11 = 0.59; $m.Matrix12 = 0.59
        $m.Matrix20 = 0.11; $m.Matrix21 = 0.11; $m.Matrix22 = 0.11
        $m.Matrix33 = 0.55; $m.Matrix44 = 1
        $attr.SetColorMatrix($m)
    }
    $g.DrawImage($logo, $dest, $crop.X, $crop.Y, $crop.Width, $crop.Height, [System.Drawing.GraphicsUnit]::Pixel, $attr)
    if ($grey) {
        $pen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(160, 140, 150, 160)), ([Math]::Max(1, $size / 32))
        $g.DrawPath($pen, $path)
    }
    $g.Dispose()
    return $bmp
}

function Write-Ico([string]$file, [int[]]$sizes, [bool]$grey) {
    $images = @()
    foreach ($s in $sizes) {
        $bmp = New-Tile $s $grey
        $ms = New-Object System.IO.MemoryStream
        if ($s -ge 256) {
            $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
        }
        else {
            # Formato DIB classico (BGRA de baixo para cima + mascara AND).
            $w = New-Object System.IO.BinaryWriter $ms
            $w.Write([uint32]40); $w.Write([int32]$s); $w.Write([int32]($s * 2))
            $w.Write([uint16]1); $w.Write([uint16]32); $w.Write([uint32]0)
            $w.Write([uint32]0); $w.Write([int32]0); $w.Write([int32]0)
            $w.Write([uint32]0); $w.Write([uint32]0)
            for ($y = $s - 1; $y -ge 0; $y--) {
                for ($x = 0; $x -lt $s; $x++) {
                    $c = $bmp.GetPixel($x, $y)
                    $w.Write([byte]$c.B); $w.Write([byte]$c.G); $w.Write([byte]$c.R); $w.Write([byte]$c.A)
                }
            }
            $stride = [int]([Math]::Ceiling($s / 32.0) * 4)
            for ($y = $s - 1; $y -ge 0; $y--) {
                $row = New-Object byte[] $stride
                for ($x = 0; $x -lt $s; $x++) {
                    if ($bmp.GetPixel($x, $y).A -eq 0) { $row[[int][Math]::Floor($x / 8)] = $row[[int][Math]::Floor($x / 8)] -bor (0x80 -shr ($x % 8)) }
                }
                $w.Write($row)
            }
            $w.Flush()
        }
        $bmp.Dispose()
        $images += , $ms.ToArray()
    }
    $out = New-Object System.IO.MemoryStream
    $bw = New-Object System.IO.BinaryWriter $out
    $bw.Write([uint16]0); $bw.Write([uint16]1); $bw.Write([uint16]$sizes.Count)
    $offset = 6 + 16 * $sizes.Count
    for ($i = 0; $i -lt $sizes.Count; $i++) {
        $s = $sizes[$i]
        $bw.Write([byte]($(if ($s -ge 256) { 0 } else { $s })))
        $bw.Write([byte]($(if ($s -ge 256) { 0 } else { $s })))
        $bw.Write([byte]0); $bw.Write([byte]0)
        $bw.Write([uint16]1); $bw.Write([uint16]32)
        $bw.Write([uint32]$images[$i].Length); $bw.Write([uint32]$offset)
        $offset += $images[$i].Length
    }
    foreach ($img in $images) { $bw.Write($img) }
    $bw.Flush()
    [System.IO.File]::WriteAllBytes((Join-Path $res $file), $out.ToArray())
    Write-Host "  $file"
}

Write-Ico "WAPhone.ico" @(256, 64, 48, 40, 32, 24, 20, 16) $false
Write-Ico "WAPhone-inactive.ico" @(32, 24, 20, 16) $true
$logo.Dispose()
