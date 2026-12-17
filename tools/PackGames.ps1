# Native sprites and the frontal step sheet. Regions are in GamesView.h.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dir="$PSScriptRoot/../assets/sprites"
$b=[Drawing.Bitmap]::new(256,144)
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
$g.InterpolationMode='NearestNeighbor'
$g.PixelOffsetMode='Half'
function Stamp($file,$sx,$sy,$w,$h,$x,$y,$dw,$dh){
    $src=[Drawing.Bitmap]::new("$dir/$file.png")
    $g.DrawImage($src,[Drawing.Rectangle]::new($x,$y,$dw,$dh),$sx,$sy,$w,$h,[Drawing.GraphicsUnit]::Pixel)
    $src.Dispose()
}
# Coral ball with a curved cream stripe
Oval 1 1 22 22 '983648'
Oval 2 2 20 20 'E64645'
Oval 3 2 18 16 'FF7257'
Shape 'FFF6D6' @(3,17,5,12,10,7,16,4,19,5,12,10,7,15,5,19)
Oval 6 4 4 3 'FFFBE4'
Stamp food 32 32 28 24 24 2 24 20
foreach($x in 49,57){
    $y=if($x -eq 49){2}else{6}
    Box $x $y 14 17 '6A385A'
    Box ($x+1) ($y+1) 12 15 'FFFBDE'
    Box ($x+2) ($y+2) 10 13 $(if($y -eq 2){'F46387'}else{'9563C6'})
    Star ($x+7) ($y+8) 'FFE77B'
}
Stamp walk 204 392 68 40 74 9 21 14
Stamp walk 272 52 28 26 72 8 9 8
Stamp food 0 86 64 44 80 2 16 13
Stamp customize 64 0 26 12 85 7 7 4
Box 73 18 4 1 'C06E35'
Box 72 20 3 1 'C06E35'
Stamp status 16 24 16 16 98 2 20 20
foreach($x in 121,126,133,138){
    $y=if($x -eq 121 -or $x -eq 138){8}else{3}
    Oval $x $y 5 6 '814782'
}
Oval 125 11 14 10 '814782'
$g.DrawImage($b,[Drawing.Rectangle]::new(145,1,14,14),0,0,24,24,[Drawing.GraphicsUnit]::Pixel)
# Wooden boxes, paw stamps and lid highlights
foreach($i in 0,1,2){
    $x=32*$i
    Box ($x+2) 30 28 17 '864333'
    Box ($x+3) 31 26 14 @('F39758','F59A60','F59957')[$i]
    Box ($x+5) 33 2 11 'FFCB78'
    Box ($x+25) 33 2 11 'E57E45'
    Box $x 24 32 9 '8A4333'
    Box ($x+1) 25 30 6 @('FF8095','29BDAE','AB83DA')[$i]
    Box ($x+2) 25 27 2 'FFE1B7'
    Oval ($x+13) 37 7 6 'FFF6CE'
    foreach($a in 11,15,19){Oval ($x+$a) 34 3 3 'FFF6CE'}
}
# Puddle, log and daisy patch
Oval 97 30 27 12 '2A91AE'
Oval 98 31 25 9 '72DFFF'
Box 102 33 11 2 'D6FFFF'
Box 111 38 7 1 'E9FFFA'
Box 131 28 18 14 '803F2B'
Box 131 29 18 11 'BA622E'
Box 131 30 18 3 'F8A458'
Oval 126 28 12 14 '783E25'
Oval 127 29 10 12 'FFCF76'
Oval 129 31 6 8 'BD6A3F'
Oval 130 32 4 6 'FFA956'
Box 140 36 7 2 '954A26'
foreach($x in 156,166){
    $y=if($x -eq 156){33}else{29}
    Box ($x+4) ($y+3) 2 9 '4A9D41'
    Oval $x ($y+1) 9 5 'FFFADD'
    Oval ($x+2) ($y-1) 5 9 'FFFADD'
    Oval ($x+3) ($y+2) 3 3 'FF9432'
}
# Hills and fence
Oval 164 5 40 19 '62BC73'
Oval 185 0 45 24 '74D076'
Oval 214 8 42 16 '61B971'
Box 164 17 92 7 '61B971'
foreach($x in 180,194,208){Box $x 26 8 20 'B06B40'; Box ($x+1) 25 6 19 'FFBD6D'}
Box 177 32 42 6 'C77B46'
Box 177 31 42 4 'FFD58B'
Oval 220 38 34 7 'FFFBEA'
Oval 225 33 14 10 'FFFBEA'
Oval 233 29 15 14 'FFFBEA'
# Front-facing steps built from Training's complete standing chest.
# Each foot rolls off the ground in turn. Keep the shoulder seam fixed.
$src=[Drawing.Bitmap]::new("$dir/training.png")
for($i=0;$i -lt 8;$i++){
    $ox=64*($i%4)
    $oy=48+40*[Math]::Floor($i/4)
    for($y=0;$y -lt 40;$y++){
        for($x=0;$x -lt 64;$x++){
            $phase=($i+$(if($x -lt 33){0}else{4}))%8
            $w=[Math]::Min(1.0,[Math]::Max(0.0,($y-20)/11))
            $dx=[int]($w*@(0,-1,-2,-3,-4,-1,2,1)[$phase])
            $lift=[int]($w*@(0,0,0,0,1,3,2,0)[$phase])
            $u=$x-$dx
            if($u -ge 0 -and $u -lt 64 -and $y+$lift -lt 40){
                $b.SetPixel(($ox+$x),($oy+$y),$src.GetPixel((128+$u),(64+$y+$lift)))
            }
        }
    }
}
$src.Dispose()
$g.Dispose()
$b.Save("$dir/games.png",[Drawing.Imaging.ImageFormat]::Png)
$b.Dispose()
