[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)] [string]$InputPath,
    [Parameter(Mandatory = $true)] [string]$OutputPath,
    [ValidateRange(2, 8)] [int]$Frames = 4,
    [ValidateRange(64, 1024)] [int]$CellSize = 320,
    [ValidateRange(0, 254)] [int]$AlphaThreshold = 4,
    [ValidateRange(0, 128)] [int]$BottomPadding = 24,
    [ValidateRange(0, 128)] [int]$HorizontalPadding = 24,
    [ValidateRange(0, 128)] [int]$TopPadding = 24
)

# Normaliza apenas a geometria de uma fileira gerada: nao pinta, nao retoca e
# nao inventa quadros. A imagem continua sendo revisada antes de entrar no runtime.
Add-Type -AssemblyName System.Drawing

$resolvedInput = (Resolve-Path -LiteralPath $InputPath).Path
$outputDirectory = Split-Path -Parent $OutputPath
if (-not (Test-Path -LiteralPath $outputDirectory))
{
    New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
}

$source = [System.Drawing.Bitmap]::FromFile($resolvedInput)
$target = New-Object System.Drawing.Bitmap ($CellSize * $Frames), $CellSize, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$graphics = [System.Drawing.Graphics]::FromImage($target)
$graphics.Clear([System.Drawing.Color]::Transparent)
$graphics.CompositingMode = [System.Drawing.Drawing2D.CompositingMode]::SourceCopy
$graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
$graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality

try
{
    $maxContentWidth = $CellSize - 2 * $HorizontalPadding
    $maxContentHeight = $CellSize - $TopPadding - $BottomPadding
    for ($frame = 0; $frame -lt $Frames; ++$frame)
    {
        $left = [math]::Floor($frame * $source.Width / $Frames)
        $rightExclusive = [math]::Floor(($frame + 1) * $source.Width / $Frames)
        $minX = $rightExclusive
        $maxX = $left - 1
        $minY = $source.Height
        $maxY = -1
        for ($x = $left; $x -lt $rightExclusive; ++$x)
        {
            for ($y = 0; $y -lt $source.Height; ++$y)
            {
                if ($source.GetPixel($x, $y).A -gt $AlphaThreshold)
                {
                    $minX = [math]::Min($minX, $x)
                    $maxX = [math]::Max($maxX, $x)
                    $minY = [math]::Min($minY, $y)
                    $maxY = [math]::Max($maxY, $y)
                }
            }
        }
        if ($maxX -lt $minX -or $maxY -lt $minY)
        {
            throw "Frame $frame nao possui pixels visiveis acima do alpha minimo."
        }

        $sourceRect = New-Object System.Drawing.Rectangle $minX, $minY, ($maxX - $minX + 1), ($maxY - $minY + 1)
        $scale = [math]::Min($maxContentWidth / $sourceRect.Width, $maxContentHeight / $sourceRect.Height)
        $targetWidth = [math]::Max(1, [math]::Round($sourceRect.Width * $scale))
        $targetHeight = [math]::Max(1, [math]::Round($sourceRect.Height * $scale))
        $targetLeft = $frame * $CellSize + [math]::Round(($CellSize - $targetWidth) / 2.0)
        $targetTop = $CellSize - $BottomPadding - $targetHeight
        $destinationRect = New-Object System.Drawing.Rectangle $targetLeft, $targetTop, $targetWidth, $targetHeight
        $graphics.DrawImage($source, $destinationRect, $sourceRect, [System.Drawing.GraphicsUnit]::Pixel)
    }

    $target.Save($OutputPath, [System.Drawing.Imaging.ImageFormat]::Png)
    Write-Output "NORMALIZED_SPRITE_ROW_SUCCESS Input=$resolvedInput Output=$OutputPath Frames=$Frames Cell=${CellSize}x$CellSize"
}
finally
{
    $graphics.Dispose()
    $target.Dispose()
    $source.Dispose()
}
