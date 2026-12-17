# Editable native pixel shapes. Atlas positions are mirrored in WalkView.h.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$sheet=[Drawing.Bitmap]::new(300,432)
$g=[Drawing.Graphics]::FromImage($sheet)
$ink='51302C'; $white='FFFDF1'; $blue='28638A'; $pink='FF8095'
function Rect($x,$y,$w,$h,$color) {
    $brush=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml("#$color"))
    $g.FillRectangle($brush,[int]$x,[int]$y,[int]$w,[int]$h)
    $brush.Dispose()
}
function Oval($x,$y,$w,$h,$color) {
    for ($i=0;$i -lt $h;$i++) {
        $v=($i+0.5)*2/$h-1
        $gap=[Math]::Floor($w*(1-[Math]::Sqrt(1-$v*$v))/2)
        Rect ($x+$gap) ($y+$i) ($w-2*$gap) 1 $color
    }
}
function Soft($x,$y,$w,$h,$color) {
    Rect ($x+2) $y ($w-4) $h $color
    Rect $x ($y+2) $w ($h-4) $color
    Rect ($x+1) ($y+1) ($w-2) ($h-2) $color
}

# All four legs and the torso are inked together in each 68x40 drawing.
# Each foot travels backwards one pixel per pixel of forward travel in
# stance, then rolls up and forward along the swing arc.
function Shape($color,$points) {
    $brush=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml("#$color"))
    $vertices=for($k=0;$k -lt $points.Length;$k+=2){
        [Drawing.Point]::new(($ox+$points[$k]),($oy+$points[$k+1]))
    }
    $g.FillPolygon($brush,[Drawing.Point[]]$vertices)
    $brush.Dispose()
}
function Spot($x,$y,$w,$h,$color) { Oval ($ox+$x) ($oy+$y) $w $h $color }
# Curves describe silhouettes in the cell's local pixel grid. All the
# overlap and shading below is baked into one transparent pose per phase.
function Fur($color,$points,$outline='') {
    $v=for($k=0;$k -lt $points.Length;$k+=2){
        [Drawing.PointF]::new(($ox+$points[$k]),($oy+$points[$k+1]))
    }
    $path=[Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddClosedCurve([Drawing.PointF[]]$v,0.44)
    $fill=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml("#$color"))
    $g.FillPath($fill,$path)
    if($outline){
        $pen=[Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml("#$outline"),1.35)
        $g.DrawPath($pen,$path)
        $pen.Dispose()
    }
    $path.Dispose()
    $fill.Dispose()
}
function Torso($row) {
    # Carry the topline from the round hip into the withers in one sweep.
    $oy=$row+$bob
    Fur 'A75123' @(12,17,14,11,21,7,33,6,44,4,52,5,57,12,56,22,49,27,39,27,29,25,20,27,14,24) '43231B'
    Fur 'C86E2C' @(13,16,16,10,24,7,35,7,44,5,49,11,44,22,31,21,22,22,15,21)
    Fur 'E48B3D' @(15,13,21,9,30,8,41,7,38,12,25,13,18,16)
    Fur 'F0A450' @(19,11,25,8,34,8,27,10)
    # Continuous belly and tapered cream bib behind the near shoulder.
    Fur 'EFBD89' @(25,22,33,21,42,18,46,9,54,8,57,16,54,24,45,27,34,25)
    Fur 'FFF2DA' @(34,23,42,19,45,12,53,8,56,16,53,23,45,25)
    Fur 'FFFAEB' @(47,10,54,9,55,17,51,21,48,18)
}

function Leg($x,$phase,$far,$hind,$reach) {
    # Support is exactly one pixel of travel per frame. The toes peel
    # off last and extend again before landing. The wrist leads the swing.
    $d=@(8,7,6,5,4,3,2,1,0,-1,-2,-3,-4,-5,-6,-7,-7,-6,-4,-1,2,5,7,8)[$phase]
    $h=@(0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,3,4,4,3,2,1)[$phase]
    if ($tuck) {
        $d=if ($hind){5-$tuck}else{-4+$tuck}
        $h=$tuck
    }
    $px=$x+$d+1.48*$reach
    $floor=38.2-$h-([int]$far*3)-0.84*$reach
    $top=14+$bob
    $bend=if($hind){-2.0}else{-1.5}
    $elbow=$x+$bend+0.25*$d
    $wrist=$px-1.0-0.18*$reach+$(if($phase -ge 17 -and $phase -le 20){1.0}else{0})
    $ankle=$floor-6
    $edge=if($far){'512F23'}else{'482719'}
    $shade=if($far){'7E3C21'}else{'B35B27'}
    $sock=if($far){'E2BA96'}else{'FFF4DF'}
    $w=if($far){4.6}elseif($hind){5.0}else{5.5}
    # Shoulder, upper arm and wrist form a single rounded contour.
    Fur $shade @(
        ($x-5),$top,($x+4),$top,($elbow+5),($top+7),
        ($wrist+3.8),($ankle-1),($px+3),($floor-3),
        ($px-4),($floor-3),($wrist-4),$ankle,
        ($elbow-5),($top+8)) $edge
    if(!$far){
        # Blend the shoulder into the coat without painting over the sock.
        $cx=$x-1
        Fur 'BE652B' @(($cx-5),($top-1),$cx,($top-4),($cx+5),$top,
            ($elbow+4),($top+7),$elbow,($top+10),($elbow-4),($top+7))
        Fur 'D88137' @(($cx-4),$top,$cx,($top-3),($cx+4),$top,
            ($elbow+2),($top+5),($elbow-3),($top+7))
    }
    if($reach -ge 8){
        # A bent wrist comes forward across the white bib during the leaf tap.
        Fur 'BE652B' @(39,16,43,12,49,13,($wrist+2),($ankle-2),
            ($wrist+1),($ankle+3),($wrist-4),($ankle+4),42,24) $edge
        Fur 'D88137' @(40,15,44,11,48,13,($wrist-1),($ankle-1),44,21)
    }
    # The toe dome projects forward of the wrist, with a tucked heel.
    $roll=if ($phase -ge 16 -and $phase -le 18){0.8}else{0}
    Fur $sock @(
        ($wrist-3.4),($ankle-1),($wrist+1),($ankle-2),
        ($px+3.8),($floor-5.8),($px+$w),($floor-3.1),($px+$w-1),($floor-0.6),
        ($px+0.3),$floor,($px-$w+1),($floor-0.3-$roll),
        ($px-$w),($floor-3-$roll)) $edge
    if(!$far){
        Fur 'FFFAEF' @(($wrist-3.3),($ankle-1),($wrist-2),($ankle-2.4),($wrist+2),($ankle-2.6),
            ($wrist+3.1),($ankle-1),($px+2.6),($floor-4),($px-3.5),($floor-3))
    }
    Fur '9F725B' @(($px-1.6),($floor-0.2),($px-1.1),($floor-2.6),($px-0.2),($floor-0.2))
    Fur 'B77F62' @(($px+1.6),($floor-0.2),($px+2.0),($floor-2.2),($px+2.7),($floor-0.3))
}

$g.SmoothingMode='AntiAlias'
for($i=0;$i -lt 32;$i++){
    $ox=68*($i%4); $oy=40*[Math]::Floor($i/4)+$(if($i -ge 20){112}else{0})
    $phase=if($i -lt 24){$i}else{0}
    $bob=@(0,0,0,0,0,0,1,1,1,1,0,0)[$phase%12]
    $reach=if($i -ge 24 -and $i -lt 27){($i-23)*4}else{0}
    $tuck=if($i -ge 30){($i-29)*2}else{0}
    if($i -ge 27 -and $i -lt 30){$bob=$i-26}
    Leg 20 (($phase+12)%24) $true $true 0
    Leg 49 (($phase+3)%24) $true $false 0
    Torso $oy
    Leg 20 $phase $false $true 0
    Leg 48 (($phase+15)%24) $false $false $reach
}
$g.SmoothingMode='None'
# Give the coat the mottled highlights and soft ink of the face sprites.
$raw=$sheet.Clone()
for ($i=0;$i -lt 32;$i++) {
    $ox=68*($i%4); $oy=40*[Math]::Floor($i/4)+$(if($i -ge 20){112}else{0})
    for ($y=2;$y -lt 39;$y++){
        for ($x=6;$x -lt 67;$x++){
            $u=$ox+$x; $v=$oy+$y
            $a=$raw.GetPixel($u,$v)
            if (!$a.A){continue}
            $light=0
            if ($a.R -gt 95 -and $a.B -lt 140){
                $light=($x*73+$y*41+$x*$y*7)%15-7+[Math]::Max(-20,17-$y)
            }
            $r=$a.R*10; $green=$a.G*10; $b=$a.B*10
            foreach($q in @($raw.GetPixel(($u-1),$v),$raw.GetPixel(($u+1),$v),$raw.GetPixel($u,($v-1)),$raw.GetPixel($u,($v+1)))){
                if(!$q.A){$q=[Drawing.Color]::FromArgb(55,30,20)}
                $r+=$q.R;$green+=$q.G;$b+=$q.B
            }
            $sheet.SetPixel($u,$v,[Drawing.Color]::FromArgb($a.A,[Math]::Min(255.0,$r/14+$light),[Math]::Min(255.0,$green/14+$light),[Math]::Max(0.0,$b/14+$light/2)))
        }
    }
}
$raw.Dispose()
# Prepack a compact wag arc around the tail root. The root stays behind
# the haunch even at the outermost pose.
$dog=[Drawing.Bitmap]::new("$PSScriptRoot/../assets/sprites/customize.png")
for($i=0;$i -lt 5;$i++){
    $rad=$i*0.17
    $cs=[Math]::Cos($rad);$sn=[Math]::Sin($rad)
    for($y=0;$y -lt 26;$y++){
        for($x=0;$x -lt 28;$x++){
            $sx=[Math]::Round(5-($x-22)*$cs+($y-21)*$sn)
            $sy=[Math]::Round(20+($x-22)*$sn+($y-21)*$cs)
            if($sx -ge 0 -and $sx -lt 24 -and $sy -ge 0 -and $sy -lt 24){
                $sheet.SetPixel((272+$x),(26*$i+$y),$dog.GetPixel((64+$sx),(36+$sy)))
            }
        }
    }
}
$dog.Dispose()

# Park oak, fir, flowering bush, cloud and sun
$ox=0;$oy=200
Shape '683B28' @(25,78,28,47,15,28,31,40,44,22,36,49,39,73,45,79)
Shape 'C27336' @(28,76,30,44,21,34,32,43,40,33,34,46,36,75)
Spot 30 55 2 14 'EA9947'
foreach($layer in 0,1,2){
    foreach($part in @(@(0,20,29),@(13,6,36),@(30,17,30),@(12,24,32),@(23,1,25),@(44,28,18))){
        $v=$part[2]-$layer*3
        Spot ($part[0]+$layer+1) ($part[1]+[Math]::Min(1,$layer)) $v $v @('265B35','53A932','9BD838')[$layer]
    }
}
foreach($a in 9,17,28,37,42){Spot $a (15+$a%11) 5 4 'D5F452'}
$ox=64
Rect 83 255 8 25 '633E26';Rect 84 255 4 25 'BC6939'
foreach($level in 2,1,0){
    $y=$level*17
    $w=14+4*$level
    Shape '174943' @(23,$y,(24+$w),($y+34),23,($y+37),(22-$w),($y+34))
    Shape '228664' @(23,($y+3),(21+$w),($y+32),23,($y+33),(25-$w),($y+32))
    Shape '52BD62' @(23,($y+3),(19+$w),($y+27),22,($y+24),(28-$w),($y+29))
    Shape '98D949' @(23,($y+4),23,($y+20),14,($y+25))
}
$ox=112
foreach($x in 0,9,20,30){Spot $x (6+$x%8) 19 17 '277D44';Spot ($x+1) (5+$x%8) 16 13 '76C437';Spot ($x+3) (5+$x%8) 10 5 'BCE851'}
foreach($x in 0,8,19){Spot $x (42-$x%7) 17 10 'D3F9FF';Spot $x (41-$x%7) 15 8 $white}
Rect 115 248 30 3 $white
Spot 3 55 24 24 'FFB633';Spot 5 56 21 21 'FFDF4E';Spot 8 58 11 5 'FFF395'
# Park bench with slats and cast feet
foreach($x in 169,201){Rect $x 239 4 22 '4C4C46';Rect ($x-1) 259 6 2 '4C4C46'}
foreach($y in 238,244,251){
    Soft 165 $y 44 6 '753E25'
    Rect 167 ($y+1) 40 4 'EF9346'
    Rect 167 ($y+1) 40 1 'FFD263'
}
# Small discoveries
$ox=164
Rect 171 210 2 12 '286B35';Spot 8 14 6 4 '4D9A22';Spot 1 16 6 3 '4D9A22'
foreach($x in 0,7){Spot $x 4 9 8 $white;Spot 4 ($x+1) 8 7 'FF9DB4'}
Spot 5 5 6 6 'FFAE24'
foreach($i in 0,1){
    $ox=182+20*$i
    $w=9-$i*3
    foreach($x in (9-$w),10){
        Spot $x 1 $w 10 '743453';Spot ($x+1) 2 ($w-2) 8 'FF7299';Spot ($x+1) 9 ($w-1) 6 'ED7140'
    }
    Rect ($ox+9) 204 2 10 '4E2C2B'
    Spot 6 1 2 3 '4E2C2B';Spot 12 1 2 3 '4E2C2B'
    Spot 6 4 2 2 $white;Spot 12 4 2 2 $white
}
$ox=222
Shape 'B45123' @(0,9,4,2,14,0,13,9,7,13,2,11,0,15)
Shape 'FFB22E' @(1,9,5,3,13,1,9,8,5,11)
Spot 20 7 9 11 '79432C';Spot 21 8 7 9 'FFE6B7'
Spot 16 1 17 11 '983823';Spot 17 1 15 9 'FF6148';Spot 20 3 4 3 $white;Spot 27 5 3 3 $white
Spot 36 2 18 12 'A85248';Spot 37 2 16 10 'FF9980'
foreach($x in 38,43,48){Spot $x 3 3 7 'FFDFBC'}
# Tracks face along the trail. The outside toes stagger towards the
# corresponding shoulder. Reverse travel reverses the pad-to-toe axis.
for($dir=0;$dir -lt 2;$dir++){
    for($side=0;$side -lt 2;$side++){
        $ox=220+12*$dir; $oy=239+11*$side
        $tone=if($side){'CD9157'}else{'C4884B'}
        Spot (1+4*$dir) 3 5 5 $tone
        foreach($toe in 0,1,2,3){
            $x=@(5,7,7,5)[$toe]
            if($toe -eq 3*$side){$x--}
            if($dir){$x=9-$x}
            Rect ($ox+$x) ($oy+3*$toe) 2 2 $tone
        }
    }
}
# Two in-between ear poses. Pin the ear fold to the approved head.
$faces=[Drawing.Bitmap]::new("$PSScriptRoot/../assets/sprites/food.png")
for($pose=0;$pose -lt 2;$pose++){
    for($x=0;$x -lt 64;$x++){
        for($y=-4;$y -lt 44;$y++){
            $dy=0
            if($x -lt 23 -and $y -lt 18){
                $dy=[int]((23-$x)*(1+2*$pose)/23*[Math]::Min(1,(18-$y)/11))
            }
            if($y+$dy -ge 0){
                $sheet.SetPixel((164+64*$pose+$x),(267+$y),$faces.GetPixel($x,(86+$y+$dy)))
            }
        }
    }
}
$faces.Dispose()
# Miniature destination vignettes
foreach($i in 0,1,2){
    $ox=36*$i;$oy=284
    Spot 1 20 34 6 '537F32'; Spot 3 19 30 5 'ACDF48'
    if($i -eq 0){
        Rect 16 294 5 14 '803F1E';Spot 6 2 23 16 '325C2C';Spot 7 0 21 15 '6EC328';Spot 10 1 13 7 'C0EF3C'
        Spot 3 17 5 5 'FF8095';Spot 26 18 4 4 $white
    }elseif($i -eq 1){
        Spot 0 14 36 13 'FFBA49';Spot 0 11 33 11 '39BCE0';Spot 9 0 16 16 'FFAE2F';Spot 10 1 14 13 'FFE246'
        foreach($x in 1,10,19){Spot $x (15+$x%2) 11 3 $white}
    }else{
        foreach($x in 0,16,8){
            $y=if($x -eq 8){0}else{5}
            Shape '105444' @($x,21,($x+9),$y,($x+18),21)
            Shape '2CAE65' @(($x+2),18,($x+9),($y+2),($x+15),18)
            Shape 'A2DF39' @(($x+4),13,($x+9),($y+2),($x+11),11)
        }
    }
}
$g.Dispose()
$sheet.Save("$PSScriptRoot/../assets/sprites/walk.png",[Drawing.Imaging.ImageFormat]::Png)
$sheet.Dispose()
