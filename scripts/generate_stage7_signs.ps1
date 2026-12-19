# Stage 7 B: generate the two stall sign textures and flat sign boards.
# Run from the repository root:
#   powershell -ExecutionPolicy Bypass -File scripts/generate_stage7_signs.ps1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$outDir = Join-Path $PSScriptRoot '..\Resources\stall'
$outDir = [System.IO.Path]::GetFullPath($outDir)
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

function New-SignTexture {
    param(
        [string]$FileName,
        [string]$Background,
        [string]$Title
    )
    $width = 512
    $height = 128
    Write-Host "generating $FileName"
    $bmp = New-Object System.Drawing.Bitmap $width, $height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $bg = [System.Drawing.ColorTranslator]::FromHtml($Background)
    $cream = [System.Drawing.ColorTranslator]::FromHtml('#FFF0D7')
    $g.Clear($bg)

    $borderPen = New-Object System.Drawing.Pen $cream, 6
    $g.DrawRectangle($borderPen, 8, 8, $width - 17, $height - 17)

    $smallFont = New-Object System.Drawing.Font('Microsoft YaHei', 24, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
    $bigFont = New-Object System.Drawing.Font('Microsoft YaHei', 54, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
    $brush = New-Object System.Drawing.SolidBrush $cream
    $format = New-Object System.Drawing.StringFormat
    $format.Alignment = [System.Drawing.StringAlignment]::Center
    $format.LineAlignment = [System.Drawing.StringAlignment]::Center

    $g.DrawString('夜市厨房', $smallFont, $brush, (New-Object System.Drawing.RectangleF 0, 14, $width, 32), $format)
    $g.DrawString($Title, $bigFont, $brush, (New-Object System.Drawing.RectangleF 0, 46, $width, 72), $format)

    $path = Join-Path $outDir $FileName
    $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose()
    $bmp.Dispose()
    Write-Host "texture $path"
}

function New-SignBoard {
    param(
        [string]$Name,
        [string]$Texture
    )
    $mtl = @"
newmtl sign
Ka 0.200000 0.200000 0.200000
Kd 1.000000 1.000000 1.000000
Ks 0.000000 0.000000 0.000000
Ns 1.000000
d 1.000000
illum 2
map_Kd $Texture

"@
    $obj = @"
mtllib $Name.mtl
o $Name
v -1.600000 -0.300000 0.000000
v 1.600000 -0.300000 0.000000
v 1.600000 0.300000 0.000000
v -1.600000 0.300000 0.000000
vt 0.000000 0.000000
vt 1.000000 0.000000
vt 1.000000 1.000000
vt 0.000000 1.000000
vn 0.000000 0.000000 1.000000
usemtl sign
f 1/1/1 2/2/1 3/3/1
f 1/1/1 3/3/1 4/4/1

"@
    Set-Content -LiteralPath (Join-Path $outDir "$Name.mtl") -Value $mtl -Encoding ASCII
    Set-Content -LiteralPath (Join-Path $outDir "$Name.obj") -Value $obj -Encoding ASCII
    Write-Host "board $Name"
}

New-SignTexture -FileName 'sign_rice.png' -Background '#BF4435' -Title '街口炒饭摊'
New-SignTexture -FileName 'sign_grill.png' -Background '#8A3A2E' -Title '巷尾炭烤摊'
New-SignBoard -Name 'sign_rice' -Texture 'sign_rice.png'
New-SignBoard -Name 'sign_grill' -Texture 'sign_grill.png'
