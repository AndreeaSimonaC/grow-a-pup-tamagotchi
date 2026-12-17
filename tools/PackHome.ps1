# Rebuild the native-size room atlas from the transparent prop sheet.
Add-Type -AssemblyName System.Drawing
$source = [Drawing.Bitmap]::new((Join-Path $PSScriptRoot '../assets/source/home/room.png'))
$icons = [Drawing.Bitmap]::new((Join-Path $PSScriptRoot '../assets/source/home/activities.png'))
$atlas = [Drawing.Bitmap]::new(128,140)
$g = [Drawing.Graphics]::FromImage($atlas)
try {
    $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
    # Source pixels, then destination pixels matching HomeView.h.
    $props = @(
        @(80,32,566,483, 0,0,68,54),
        @(720,25,430,512, 68,0,34,42),
        @(183,516,355,408, 102,0,26,32),
        @(764,604,280,278, 102,32,18,18),
        @(30,934,1192,304, 0,54,118,32)
    )
    foreach ($p in $props) {
        $dest = [Drawing.Rectangle]::new($p[4],$p[5],$p[6],$p[7])
        $g.DrawImage($source,$dest,$p[0],$p[1],$p[2],$p[3],[Drawing.GraphicsUnit]::Pixel)
    }
    # Two rows of four transparent activity sprites, plus HUD-size bowl and moon.
    $cell = $icons.Width / 4
    for ($i=0; $i -lt 8; $i++) {
        $col = $i % 4
        $row = [Math]::Floor($i / 4)
        $dest = [Drawing.Rectangle]::new((22*$col),(96+22*$row),22,22)
        $g.DrawImage($icons,$dest,($col*$cell),($row*$icons.Height/2),$cell,($icons.Height/2),[Drawing.GraphicsUnit]::Pixel)
    }
    $g.DrawImage($icons,[Drawing.Rectangle]::new(88,96,12,12),0,0,$cell,($icons.Height/2),[Drawing.GraphicsUnit]::Pixel)
    $g.DrawImage($icons,[Drawing.Rectangle]::new(100,96,10,10),(2*$cell),($icons.Height/2),$cell,($icons.Height/2),[Drawing.GraphicsUnit]::Pixel)
    $atlas.Save((Join-Path $PSScriptRoot '../assets/sprites/home.png'),[Drawing.Imaging.ImageFormat]::Png)
} finally {
    $g.Dispose()
    $atlas.Dispose()
    $source.Dispose()
    $icons.Dispose()
}
