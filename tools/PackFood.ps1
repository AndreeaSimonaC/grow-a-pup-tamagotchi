# Source and destination rectangles for the ribbon, kibble, treat and water.
Add-Type -AssemblyName System.Drawing
$source = [Drawing.Bitmap]::new((Join-Path $PSScriptRoot '../assets/source/food/menu.png'))
$parts = [Drawing.Bitmap]::new((Join-Path $PSScriptRoot '../assets/source/food/actions.png'))
$seated = [Drawing.Bitmap]::new((Join-Path $PSScriptRoot '../assets/source/customize/seated.png'))
$details = [Drawing.Bitmap]::new((Join-Path $PSScriptRoot '../assets/source/food/details.png'))
$atlas = [Drawing.Bitmap]::new(128,202)
$g = [Drawing.Graphics]::FromImage($atlas)
try {
    $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
    $regions = @(
        @(36,64,1464,432, 0,0,108,32),
        @(24,576,515,396, 0,32,27,21),
        @(584,582,442,382, 32,32,28,24),
        @(1132,570,320,410, 60,32,19,24)
    )
    foreach ($r in $regions) {
        $dest = [Drawing.Rectangle]::new($r[4],$r[5],$r[6],$r[7])
        $g.DrawImage($source,$dest,$r[0],$r[1],$r[2],$r[3],[Drawing.GraphicsUnit]::Pixel)
    }
    # Bowls, hearts, a closed chewing muzzle and a lapping tongue.
    $actions = @(
        @(620,670,440,265, 0,56,46,27),
        @(82,676,450,263, 46,56,46,27),
        @(1170,690,255,225, 92,56,14,12),
        @(1170,690,255,225, 108,56,9,8),
        @(334,319,207,172, 66,86,22,18),
        @(1060,405,105,110, 90,86,10,12)
    )
    foreach ($r in $actions) {
        $dest = [Drawing.Rectangle]::new($r[4],$r[5],$r[6],$r[7])
        $g.DrawImage($parts,$dest,$r[0],$r[1],$r[2],$r[3],[Drawing.GraphicsUnit]::Pixel)
    }
    # Smaller biscuit portions and splash particles.
    foreach ($r in @(@(66,106,19,16),@(87,106,10,9))) {
        $dest = [Drawing.Rectangle]::new($r[0],$r[1],$r[2],$r[3])
        $g.DrawImage($source,$dest,584,582,442,382,[Drawing.GraphicsUnit]::Pixel)
    }
    $g.DrawImage($source,[Drawing.Rectangle]::new(100,106,5,7),1132,570,320,410,[Drawing.GraphicsUnit]::Pixel)
    # Copy the approved head pixels down to the chin, omitting the shoulders.
    for ($x=0; $x -lt 64; $x++) {
        $bottom = [Math]::Max(35,44-[int]([Math]::Abs($x-32)*0.45))
        for ($y=0; $y -lt $bottom; $y++) {
            $pixel = $seated.GetPixel($x,$y)
            if ($y -lt 7 -and $x -ge 27 -and $pixel.R -gt 220) { continue }
            if ($y -lt 2 -and $x -lt 6) { continue }
            $atlas.SetPixel($x,86+$y,$pixel)
        }
    }
    # Chewing, two lip-lick positions, loose kibble, ripples and the empty dish.
    $detailsRects = @(
        @(90,218,376,258, 0,134,26,18),
        @(580,218,376,258, 26,134,26,18),
        @(1070,218,376,258, 52,134,26,18),
        @(185,742,129,122, 80,134,6,6),
        @(495,740,401,120, 80,142,14,4),
        @(495,740,401,120, 96,142,24,6),
        @(995,640,504,304, 80,150,46,27)
    )
    foreach ($r in $detailsRects) {
        $dest = [Drawing.Rectangle]::new($r[4],$r[5],$r[6],$r[7])
        $g.DrawImage($details,$dest,$r[0],$r[1],$r[2],$r[3],[Drawing.GraphicsUnit]::Pixel)
    }
    # Two shorter extensions of the tongue for lapping.
    $g.DrawImage($parts,[Drawing.Rectangle]::new(106,86,10,8),1060,405,105,110,[Drawing.GraphicsUnit]::Pixel)
    $g.DrawImage($parts,[Drawing.Rectangle]::new(116,86,10,5),1060,405,105,110,[Drawing.GraphicsUnit]::Pixel)
    # Perked ear pose: lift only the folded tip, anchored at the ear root.
    # Sample back from the raised tip to avoid holes at the ear fold.
    for ($x=0; $x -lt 64; $x++) {
        for ($y=-5; $y -lt 44; $y++) {
            $lift = if ($x -lt 23 -and $y -lt 18) { [int]((23-$x)*0.20*[Math]::Min(1,(18-$y)/11)) } else { 0 }
            if ($y+$lift -ge 0) { $atlas.SetPixel($x,158+$y,$atlas.GetPixel($x,86+$y+$lift)) }
        }
    }
    $atlas.Save((Join-Path $PSScriptRoot '../assets/sprites/food.png'),[Drawing.Imaging.ImageFormat]::Png)
} finally {
    $g.Dispose()
    $atlas.Dispose()
    $source.Dispose()
    $details.Dispose()
    $parts.Dispose()
    $seated.Dispose()
}
