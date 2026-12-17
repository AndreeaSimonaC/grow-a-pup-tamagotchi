# Native sprites. The seven chest/haunch poses share planted toe registration.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dir="$PSScriptRoot/../assets/sprites"
$dog=[Drawing.Bitmap]::new("$dir/customize.png")
$b=[Drawing.Bitmap]::new(256,144)
$g=[Drawing.Graphics]::FromImage($b)
function PaintShape($x,$y,$w,$h,$hex,$round=$true){
    $brush=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml("#$hex"))
    if($round){$g.FillEllipse($brush,$x,$y,$w,$h)}else{$g.FillRectangle($brush,$x,$y,$w,$h)}
    $brush.Dispose()
}
function Oval($x,$y,$w,$h,$hex){PaintShape $x $y $w $h $hex}
function Box($x,$y,$w,$h,$hex){PaintShape $x $y $w $h $hex $false}
$ink='633524'
# Sit and Down silhouettes
foreach($x in 0,24){
    $y=if($x){8}else{2}
    Oval ($x+12) $y 9 9 $ink
    Box ($x+19) ($y+4) 4 3 $ink
    Oval ($x+11) ($y+1) 5 7 '995032'
    if(!$x){
        Oval 10 8 8 13 $ink
        Oval 6 13 9 8 $ink
        Box 15 14 2 7 $ink
        Box 15 19 5 2 $ink
        Oval 2 16 7 5 $ink
        Box 2 14 2 4 $ink
    }else{
        Oval 28 13 15 8 $ink
        Box 39 19 8 2 $ink
        Box 26 17 7 3 $ink
        Box 25 15 2 4 $ink
    }
}
foreach($a in @(@(49,8),@(54,3),@(61,3),@(66,8))){
    Oval $a[0] $a[1] 5 6 $ink
    Oval ($a[0]+1) ($a[1]+1) 3 4 'FF9872'
}
Oval 53 11 14 11 $ink
Oval 55 12 10 8 'FF8095'
function Ball($x,$y,$s){
    Oval $x $y $s $s $ink
    Oval ($x+1) ($y+1) ($s-2) ($s-2) '73AE3D'
    Oval ($x+1) ($y+1) ($s-3) ($s-4) 'C3E84D'
    for($i=2;$i -lt $s-2;$i++){
        $v=[int](($s-2)*(.5+.18*[Math]::Cos(4*$i/$s)))
        Box ($x+$i) ($y+$v) 1 2 'FFFECA'
    }
    Box ($x+3) ($y+2) 3 1 'FFFFFF'
}
Ball 74 2 20
Ball 96 0 12
# Cloud, hedge, flowers and rope toy
Oval 110 9 34 8 'FFFDE8'
Oval 114 4 15 12 'FFFDE8'
Oval 123 1 16 15 'FFFDE8'
foreach($x in 145,153,161,170){
    $y=($x*7)%9
    Oval $x $y 16 17 '4EA971'
    Oval $x $y 16 12 '85D36C'
    Oval ($x+3) ($y+2) 6 3 'BBE582'
}
Box 145 15 41 9 '4EA971'
foreach($x in 188,198){
    $color=if($x -eq 188){'FFFDEB'}else{'FF8996'}
    Box ($x+4) 5 1 6 '499259'
    Oval $x 2 9 4 $color
    Oval ($x+2) 0 5 8 $color
    Oval ($x+3) 2 3 4 'FFB436'
}
foreach($x in 210,226){
    Oval $x 4 9 9 'BF503A'
    Oval $x 3 9 8 'FF885A'
    Box ($x+2) 4 4 2 'FFD58E'
}
Box 216 6 13 5 '286C86'
foreach($x in 216,220,224){Box $x 6 3 4 '55D5D5';Box ($x+1) 6 2 1 'CAFFEB'}
# Body cells 64x40. Raised chest tapers into the same stationary forefeet.
for($n=0;$n -le 6;$n++){
    $ox=64*($n%4)
    $oy=24+40*[Math]::Floor($n/4)
    # Rounded haunch behind the bib. Close the tiny transparent notch
    # where the seated sprite normally overlaps its tail.
    if($n -lt 5){
        Oval ($ox+39-$n) ($oy+16) (15-$n) 18 '603B25'
        Oval ($ox+40-$n) ($oy+17) (13-$n) 16 'BC6A31'
    }
    for($v=32;$v -lt 72;$v++){
        for($u=0;$u -lt 64;$u++){
            $y=$v+[int]($n*[Math]::Min(1.0,[Math]::Max(0.0,(63-$v)/16)))
            if($y -lt 38){continue}
            $x=$u
            if($v -ge 43){
                # Tuck the far haunches inward and upward as the knees straighten.
                $edge=if($v -lt 58){17}else{19}
                if($n -ge 3 -and $v -ge 43 -and $v -lt 59 -and $u -ge 47){
                    # Continue the white foreleg's outer contour past the hip.
                    if($u -gt 48-[int](($v-43)/7)){continue}
                }
                if($u -lt $edge -or $u -ge (66-$edge)){
                    $x+=[Math]::Sign($u-32)*[int]($n*1.7*[Math]::Min(1.0,($v-43)/10))
                    $y+=[int]($n*.65)
                }
            }
            if($x -ge 0 -and $x -lt 64 -and $y -lt 72){
                $pixel=$dog.GetPixel($x,$y)
                if($pixel.A -gt 0){$b.SetPixel(($ox+$u),($oy+$v-32),$pixel)}
            }
        }
    }
}
# Three quarter views for the fetch pivot. Step the far feet behind
# the frontal chest. Each cell has the same muzzle axis at column 42.
$walk=[Drawing.Bitmap]::new("$dir/walk.png")
for($i=0;$i -lt 3;$i++){
    $start=64*$i
    $phase=@(18,20,23)[$i]
    $sx=68*($phase%4)
    $sy=if($phase -lt 20){160}else{312}
    for($y=0;$y -lt 40;$y++){
        for($x=0;$x -lt 64;$x++){
            $src=$x+7-6*($i+1)
            if($src -ge 0 -and $src -lt 39){
                $b.SetPixel(($start+$x),(104+$y),$walk.GetPixel(($sx+$src),($sy+$y)))
            }
            if($x -ge 10){
                $px=$b.GetPixel((128+$x-10),(64+$y))
                if($px.A -gt 0){$b.SetPixel(($start+$x),(104+$y),$px)}
            }
        }
    }
}
$walk.Dispose()
$g.Dispose()
$dog.Dispose()
$b.Save("$dir/training.png",[Drawing.Imaging.ImageFormat]::Png)
$b.Dispose()
