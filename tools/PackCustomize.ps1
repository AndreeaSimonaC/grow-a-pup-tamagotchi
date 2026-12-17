# Repack the native RGBA layers. The large parts.png is the chest and tail art master.
Add-Type -AssemblyName System.Drawing
$source = Join-Path $PSScriptRoot '../assets/source/customize'
$atlas = [Drawing.Bitmap]::new(256,128)
$graphics = [Drawing.Graphics]::FromImage($atlas)
$graphics.CompositingMode = [Drawing.Drawing2D.CompositingMode]::SourceCopy
$regions = @(
    @('seated',0,0), @('open',64,0), @('half',64,12), @('closed',64,24),
    @('tail0',64,36), @('tail1',88,36), @('tail2',112,36),
    @('bandana',90,0), @('bow',120,0), @('cap',143,0), @('collar',184,0),
    @('heading',0,72), @('check',104,72), @('left',160,72), @('right',172,72),
    @('paw',184,72), @('accent',200,72), @('scarf-icon',136,36),
    @('cap-icon',158,36), @('collar-icon',180,36), @('idle',28,100),
    @('focus',0,100), @('shadow',56,100)
)
try {
    foreach ($region in $regions) {
        $sprite = [Drawing.Bitmap]::new((Join-Path $source ($region[0]+'.png')))
        try { $graphics.DrawImageUnscaled($sprite,$region[1],$region[2]) }
        finally { $sprite.Dispose() }
    }
    $atlas.Save((Join-Path $PSScriptRoot '../assets/sprites/customize.png'),[Drawing.Imaging.ImageFormat]::Png)
} finally {
    $graphics.Dispose()
    $atlas.Dispose()
}

