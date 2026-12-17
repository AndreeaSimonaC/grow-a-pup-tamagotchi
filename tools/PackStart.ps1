# Repack the native RGBA layers. The large blink.png is the eyelid art master.
Add-Type -AssemblyName System.Drawing
$source = Join-Path $PSScriptRoot '../assets/source/start'
$atlas = [Drawing.Bitmap]::new(256,192)
$graphics = [Drawing.Graphics]::FromImage($atlas)
$graphics.CompositingMode = [Drawing.Drawing2D.CompositingMode]::SourceCopy
$regions = @(
    @('title',0,0), @('lean',92,0), @('open',160,0), @('half',160,16),
    @('closed',160,32), @('hearts',190,0), @('cloud',206,0), @('meadow',0,60),
    @('yellow',128,60), @('cream',128,85), @('new-game',128,110),
    @('continue',128,124), @('no-save',128,138)
)
try {
    foreach ($region in $regions) {
        $sprite = [Drawing.Bitmap]::new((Join-Path $source ($region[0]+'.png')))
        try { $graphics.DrawImageUnscaled($sprite,$region[1],$region[2]) }
        finally { $sprite.Dispose() }
    }
    $atlas.Save((Join-Path $PSScriptRoot '../assets/sprites/start.png'),[Drawing.Imaging.ImageFormat]::Png)
} finally {
    $graphics.Dispose()
    $atlas.Dispose()
}
