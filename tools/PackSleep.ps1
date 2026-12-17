# Editable, native-resolution layers for SleepView. The bed rim and quilt
# are separate foreground layers. No screen captures are used as artwork.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dir="$PSScriptRoot/../assets/sprites"
$b=[Drawing.Bitmap]::new(272,290)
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
# Three action icons
foreach($x in 2,17){foreach($y in 5,15){Oval $x $y 6 6 '694478'}}
Oval 2 5 21 16 '694478'
Oval 3 6 19 14 'B47EDA'
Oval 4 6 17 11 'E2BCFF'
Box 6 8 7 2 'FFF6E0'
Box 12 3 7 2 '694478'
Box 16 5 2 2 '694478'
Box 14 7 2 2 '694478'
Box 12 9 7 2 '694478'
Moon 26 3 19
Star 41 6 'FF996B'
Star 45 12 'FFA353'
foreach($x in 51,59,67){Box $x (3+[Math]::Abs($x-59)/2) 2 4 'EC7435'}
Oval 52 9 16 14 'E57836'
Oval 53 10 14 13 'FFCF38'
Oval 55 11 10 9 'FFF08A'
Box 49 16 22 8 '3D99B6'
Box 49 16 22 2 'A6F0EE'
Box 54 20 12 2 '8BE5DF'
# Sky ornaments and scalloped curtains
Moon 74 1 19
Star 99 5 'FFD454'
Oval 106 2 15 15 'FFB033'
Oval 107 3 13 13 'FFF683'
Oval 230 18 26 5 'FFFBE1'
Oval 233 14 10 8 'FFFBE1'
Oval 241 11 12 10 'FFFBE1'
foreach($i in 0,1){
    $g.TranslateTransform((126+24*$i),0)
    $dark=@('B75549','56365D')[$i]
    $base=@('FF9662','915578')[$i]
    $light=@('FFD083','C07A8D')[$i]
    Shape $dark @(0,0,24,0,21,15,16,24,10,31,16,55,1,55)
    Shape $base @(1,1,22,1,18,19,9,30,14,53,2,53)
    Shape $light @(4,2,10,2,6,26,4,30)
    Shape $light @(16,2,20,2,16,15,9,25)
    Box 4 36 2 15 $light
    Box 0 29 12 5 $dark
    Box 1 30 10 3 'FFC452'
    $g.ResetTransform()
}
# Bedside lamp on / off
foreach($i in 0,1){
    $g.TranslateTransform((175+26*$i),0)
    Oval 4 27 18 5 '613956'
    Box 11 14 4 15 'A45D45'
    Oval 7 23 12 7 'CE7954'
    Oval 8 23 8 4 'FFBF74'
    Shape '74394A' @(0,18,6,1,20,1,26,18,22,20,4,20)
    Shape @('FFBD53','865A78')[$i] @(2,18,7,2,19,2,24,18)
    Shape @('FFF39D','AF7990')[$i] @(6,17,10,2,16,2,19,17)
    Oval 2 16 22 4 @('FFF9BC','D0927E')[$i]
    $g.ResetTransform()
}
# Back bolster, cushion and lower rim
Oval 0 26 106 44 '673867'
Oval 1 27 104 41 'B36BC5'
Oval 3 28 100 35 'E294DB'
Oval 8 31 90 30 'FFD2E1'
Oval 8 36 90 28 'AE5A9B'
Oval 6 41 94 27 'F097B2'
Oval 8 42 90 23 'FFC5C2'
Oval 21 46 63 17 'D780A0'
Shape '643467' @(0,73,4,72,16,78,32,81,73,81,89,78,102,72,106,73,103,84,94,90,74,94,32,94,12,90,3,84)
Shape 'A560B7' @(2,74,16,79,32,82,73,82,89,79,104,74,101,83,93,89,74,92,32,92,12,89,5,84)
Shape 'D78AD6' @(3,75,15,79,32,82,73,82,91,79,103,75,100,80,87,84,65,86,33,86,14,83)
foreach($x in 17,34,72,89){Box $x 84 2 5 '854593'}
Oval 49 86 8 5 'FFE4CF'
foreach($x in 47,52,57){Oval $x (82+[int]([Math]::Abs($x-52)/3)) 3 3 'FFE4CF'}
# Blanket, its folded edge clears the muzzle
Shape '327885' @(0,101,6,96,23,98,33,103,51,103,65,98,78,97,84,102,80,124,3,124)
Shape '50C9BF' @(1,102,7,97,23,99,33,104,51,104,65,99,77,98,83,102,79,123,4,123)
Shape 'AAEADB' @(2,102,7,97,23,99,33,104,51,104,65,99,77,98,82,102,81,106,67,104,51,108,32,108,12,103,3,107)
foreach($x in 12,25,38,51,64,76){Star $x (110+$x%4) 'FFF3AE'}
# Small folded throw for the menu
Box 89 101 25 12 '27737C'
Box 90 100 23 11 '50C9BF'
Box 91 101 21 3 'B4F1D9'
Star 101 106 'FFDE81'
# Resting variants use the original Vet pose coordinates. The outer
# feet tuck in gently, and the ear lifts at its fold for two twitch keys.
$vet=[Drawing.Bitmap]::new("$dir/vet.png")
$walk=[Drawing.Bitmap]::new("$dir/walk.png")
for($i=0;$i -lt 5;$i++){
    $index=[Math]::Min(2,$i)
    $ox=68*($i%3)
    $oy=if($i -lt 3){134}else{58}
    if($i -ge 3){$ox+=116}
    for($y=0;$y -lt 76;$y++){
        for($x=0;$x -lt 66;$x++){
            $src=$x
            if($y -ge 62 -and ($x -lt 23 -or $x -gt 43)){
                $src+=[Math]::Sign($x-33)*[int](($y-62)*$index/9)
            }
            if($src -lt 0 -or $src -ge 66){continue}
            $pixel=$vet.GetPixel((100*$index+$src),(408+$y))
            if($i -ge 3 -and $x -ge 1 -and $x -lt 24 -and $y -ge 22 -and $y -lt 44){
                $pixel=$walk.GetPixel((164+64*($i-3)+$x-1),(263+$y-22))
            }
            $b.SetPixel(($ox+$x),($oy+$y),$pixel)
        }
    }
}
# Waking stretch. Registration and chest match Vet key 8. Fan both
# white socks out from the shoulders and keep their original toe edges.
for($i=1;$i -le 3;$i++){
    $ox=68*($i-1)
    for($y=0;$y -lt 79;$y++){
        for($x=0;$x -lt 66;$x++){
            $src=$x
            $sy=$y
            if($y -ge 56 -and ($x -lt 26 -or $x -gt 40)){
                $u=[Math]::Min(1.0,($y-56)/12)
                $src-=[Math]::Sign($x-33)*[int]($i*$u)
                $sy-=[int]($i*$u)
            }
            if($sy -lt 76){
                $b.SetPixel(($ox+$x),(210+$y),$vet.GetPixel((200+$src),(256+$sy)))
            }
        }
    }
}
$vet.Dispose()
$walk.Dispose()
$g.Dispose()
$b.Save("$dir/sleep.png",[Drawing.Imaging.ImageFormat]::Png)
$b.Dispose()
