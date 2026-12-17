# Original journal glyphs and native activity stamps. Coordinates in StatusView.h.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dir="$PSScriptRoot/../assets/sprites"
$b=[Drawing.Bitmap]::new(216,64)
$g=[Drawing.Graphics]::FromImage($b)
function Brush($hex){[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml("#$hex"))}
function Oval($x,$y,$w,$h,$hex){
    $p=Brush $hex
    $g.FillEllipse($p,$x,$y,$w,$h)
    $p.Dispose()
}
function Box($x,$y,$w,$h,$hex){
    $p=Brush $hex
    $g.FillRectangle($p,$x,$y,$w,$h)
    $p.Dispose()
}
function Shape($hex,$data){
    $p=Brush $hex
    $points=for($i=0;$i -lt $data.Length;$i+=2){[Drawing.Point]::new($data[$i],$data[$i+1])}
    $g.FillPolygon($p,[Drawing.Point[]]$points)
    $p.Dispose()
}
function Star($x,$y,$color){
    Box ($x-1) ($y-3) 2 6 $color
    Box ($x-3) ($y-1) 6 2 $color
    Box ($x-1) ($y-1) 2 2 'FFFECA'
}
function Moon($x,$y,$d){
    Oval $x $y $d $d '9D5441'
    Oval ($x+1) ($y+1) ($d-2) ($d-2) 'FFCC52'
    Oval ($x+2) ($y+2) ($d-5) ($d-5) 'FFE685'
    $g.CompositingMode='SourceCopy'
    $g.FillEllipse([Drawing.Brushes]::Transparent,($x+7),($y-3),($d-4),($d-4))
    $g.CompositingMode='SourceOver'
}

# Tabs: heart, portrait, rosette and hand-bound diary.
function Heart($x,$y,$scale){
    $g.TranslateTransform($x,$y)
    $g.ScaleTransform($scale,$scale)
    Shape '942F50' @(1,4,4,1,8,1,11,4,14,1,18,1,21,4,21,10,11,20,1,10)
    Shape 'F15E7B' @(2,4,5,2,8,2,11,5,14,2,17,2,20,4,20,9,11,18,2,9)
    Shape 'FF91A2' @(2,4,5,2,8,2,11,5,14,2,17,2,20,4,20,7,3,9)
    Box 4 4 4 2 'FFF4D4'
    $g.ResetTransform()
}
Heart 1 1 1
Box 25 3 22 18 '8F513A'
Box 26 4 20 16 'FFA569'
Box 27 5 18 13 'FFF5D4'
Oval 28 5 16 13 '85E2DA'
Box 32 19 8 1 'FFF6D6'
Shape 'B34155' @(54,9,66,9,71,22,66,20,63,23,60,15,57,23,54,20,49,22)
Shape 'FF8095' @(55,10,65,10,69,20,65,18,63,21,60,14,57,21,54,18,51,20)
Oval 51 0 18 18 'B96925'
Oval 52 1 16 16 'FFAE34'
Oval 54 3 12 12 'FFEC7D'
Star 60 9 'EF8532'
Box 75 2 18 20 '69423E'
Box 76 3 16 18 'FFF3D1'
Box 75 2 18 17 '176B68'
Box 78 3 14 15 '29BDAE'
foreach($y in 5,10,15){Box 73 $y 5 2 '885330';Box 73 $y 5 1 'FFBD55'}
Box 87 2 3 7 'FF8095'
function Paw($x,$y,$color){
    Oval ($x+2) ($y+5) 7 5 $color
    foreach($p in @(@(0,3),@(3,0),@(6,0),@(9,3))){Oval ($x+$p[0]) ($y+$p[1]) 2 3 $color}
}
Paw 80 6 'FFFFDD'
Paw 98 4 'FFD294'
# Binding ring and page arrow
Oval 118 0 7 7 'E3B18D'
Oval 119 1 5 5 '9B6854'
Box 112 2 10 4 'A85639'
Box 112 2 10 3 'FFC452'
Box 113 2 8 1 'FFF4BC'
Shape '1A756B' @(130,1,136,6,130,11,130,8,133,6,130,4)
# Six tiny needs indicators
Heart 16 25 .72
Shape 'CB6733' @(39,24,47,24,42,30,47,30,35,40,38,33,33,33)
Shape 'FFBF27' @(40,25,45,25,40,31,44,31,37,37,40,32,35,32)
Box 49 31 13 8 'A74064'
Box 50 31 11 7 'FF8095'
Box 51 32 9 2 'FFC2C9'
foreach($v in @(@(52,26,6),@(58,24,5),@(60,30,4))){
    $x,$y,$d=$v
    Oval $x $y $d $d '2AA9BD'
    Oval ($x+1) ($y+1) ($d-2) ($d-2) 'CEFCF6'
}
Oval 65 25 14 14 '1A756B'
Oval 66 26 12 12 '29BDAE'
Box 70 28 4 8 'FFFCDE'
Box 68 30 8 4 'FFFCDE'
# Reuse original stamps from the approved atlases without loading them all at runtime.
$g.InterpolationMode='NearestNeighbor'
$g.PixelOffsetMode='Half'
function Stamp($file,$sx,$sy,$w,$h,$x,$y,$dw,$dh){
    $src=[Drawing.Bitmap]::new("$dir/$file.png")
    $g.DrawImage($src,[Drawing.Rectangle]::new($x,$y,$dw,$dh),$sx,$sy,$w,$h,[Drawing.GraphicsUnit]::Pixel)
    $src.Dispose()
}
Stamp customize 0 0 64 44 28 6 16 11
Stamp customize 64 0 26 12 33 10 7 3
Stamp home 88 96 12 12 2 26 12 12
Stamp food 60 32 19 24 82 24 12 16
Stamp food 0 32 27 21 0 42 24 19
Stamp food 32 32 28 24 24 42 24 20
Stamp food 60 32 19 24 51 40 19 24
Stamp home 22 96 22 22 73 41 22 22
Stamp home 66 96 22 22 97 41 22 22
Stamp home 22 118 22 22 121 41 22 22
Stamp sleep 0 0 24 24 144 40 24 24
Stamp sleep 24 0 24 24 168 40 24 24
Stamp vet 0 0 24 24 192 40 24 24
$g.Dispose()
$b.Save("$dir/status.png",[Drawing.Imaging.ImageFormat]::Png)
$b.Dispose()
