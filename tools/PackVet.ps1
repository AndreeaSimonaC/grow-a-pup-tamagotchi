# Editable native pixel shapes. Atlas positions are mirrored in VetView.h.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$sheet=[Drawing.Bitmap]::new(300,560)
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

# Instruments. Icons occupy the first four 24px cells.
function Heart($x,$y) {
    for ($i=0;$i -lt 9;$i++){
        Rect ($x+$i) ($y+5+$i) (18-2*$i) 1 '9C3A4B'
        if($i -lt 8){Rect ($x+$i+1) ($y+5+$i) (16-2*$i) 1 'FF637B'}
    }
    foreach($d in 0,8){Oval ($x+$d) $y 10 9 '9C3A4B';Oval ($x+$d+1) ($y+1) 8 8 'FF637B'}
    Rect ($x+3) ($y+2) 3 2 $white; Rect ($x+6) ($y+5) 6 4 'FF637B'
}
function CrossMark($x,$y) {
    Rect ($x+3) $y 4 10 'E84C66'; Rect $x ($y+3) 10 4 'E84C66'
    Rect ($x+3) ($y+1) 1 4 'FF9E98'
}
foreach($x in 2,12){Rect $x 3 3 8 '274565'; Rect ($x+1) 4 1 6 '9FDFF3'; Soft ($x-1) 2 5 4 $ink}
Rect 4 10 9 3 '274565';Rect 6 12 5 2 '274565';Rect 7 14 3 5 '244971'
Rect 9 18 10 3 '244971';Rect 17 12 3 8 '244971';Rect 10 19 8 1 '29BDAE'
Oval 14 6 10 10 '243E5A';Oval 15 7 8 8 '7CB6DA';Oval 17 8 5 5 $white
Soft 28 5 16 18 $ink; Soft 29 6 14 16 '138A80';Soft 30 7 12 12 '41C9AE'
Soft 29 1 14 6 $ink;Rect 30 2 12 4 'FFB84C';Rect 31 2 9 1 $white
Rect 29 9 14 11 $white; CrossMark 31 9
for($i=0;$i -lt 13;$i++){Soft (49+$i) (13-$i) 10 10 '84452B'}
for($i=0;$i -lt 13;$i++){Soft (50+$i) (14-$i) 8 8 'FFBD72'}
Soft 56 7 8 8 'FFE8BD';Rect 59 9 2 4 $pink;Rect 58 10 4 2 $pink
Rect 52 16 2 2 'BD7342';Rect 66 5 2 2 'BD7342'
Soft 73 12 22 10 $ink;Soft 74 13 20 8 'FF8993';Soft 75 13 18 5 $white; Heart 75 2
# Ear scope, thermometer, spoon (full and empty), cloth, wrap and spot
Soft 97 6 17 6 $ink;Rect 98 7 12 4 'FFAE66';Oval 95 3 11 11 '284A65';Oval 96 4 9 9 '61B7CE';Oval 98 5 5 6 $white
Soft 118 6 25 6 '39587E';Rect 119 7 22 4 $white; Rect 121 8 12 2 'F96772';Rect 134 7 6 4 '57BCCA'
foreach($y in 26,37){
    Rect 109 $y 18 4 '3F5066';Rect 109 ($y+1) 17 2 'CADFE6'
    Oval 97 ($y-3) 15 9 '3F5066';Oval 98 ($y-2) 13 6 'FFF5E3'
    Oval 99 ($y-2) 11 4 $(if($y -eq 26){'FFA047'}else{'B8DFEE'})
}
Soft 130 23 17 17 '6185A3';Soft 131 24 15 15 'B4E3FB'; Soft 132 25 12 11 $white;Rect 134 31 10 2 '85D7E2'
Soft 150 25 13 9 'A46040';Soft 151 26 11 7 'FFCA86'; Rect 152 27 9 1 $white; Rect 155 28 3 5 'F56E77';Rect 154 29 5 2 'F56E77'
Oval 166 25 6 5 'F39C89';Rect 168 26 2 3 'DF8068'
# Wall kit, shelf, paw plaque
Soft 8 26 14 9 $ink;Rect 10 28 10 5 'ACE6D9';Soft 1 31 28 19 '966141';Soft 2 32 26 17 'F1C6AF';Soft 3 32 24 15 $white;CrossMark 10 35
Soft 32 45 32 5 '975B38'; Rect 33 46 30 2 'F7B470'
foreach($x in 34,44,54){$y=if($x -eq 44){32}else{36}; Rect ($x+1) ($y-4) 6 5 '885332';Soft $x $y 8 (45-$y) '39675D'; Soft ($x+1) ($y+1) 6 (43-$y) $(if($x -eq 44){'FF8799'}else{'FEBA57'}); Rect ($x+2) ($y+3) 4 4 $white}
Soft 68 26 24 24 '5FA88F';Soft 70 28 20 20 $white
Oval 75 38 10 7 '238578'; foreach($x in 73,77,81,85){Oval $x $(if($x -eq 73 -or $x -eq 85){35}else{32}) 3 4 '238578'}
# Teal table and rosy bed
Soft 4 61 100 12 '507083'; Rect 7 63 94 9 'CCE8E4';Rect 12 65 84 7 'F7FFFF'
Soft 0 52 108 14 '267C78';Soft 1 53 106 11 '29BDAE';Soft 3 53 102 7 '82E3CE';Rect 7 54 94 1 'CCFFEC'
Oval 0 76 108 27 'AA4C58';Oval 1 76 106 24 'F48085';Oval 1 73 106 21 'B14760';Oval 2 74 104 19 'FFACAB';Oval 7 77 94 14 'FFE3C4'
foreach($x in 24,50,76){Oval $x 95 6 4 $white;Rect $x 93 2 1 $white;Rect ($x+4) 93 2 1 $white}
# Recovery. Each cell has one complete 64x76 silhouette and a strip of
# neckline overlays. Coordinates below are in the seated puppy's local space.
# The same approved head, chest, toes and coat pixels are used in each pose.
$dog=[Drawing.Bitmap]::new("$PSScriptRoot/../assets/sprites/customize.png")
$face=[Drawing.Bitmap]::new("$PSScriptRoot/../assets/sprites/food.png")
function Stamp($src,$sx,$sy,$w,$h,$x,$y) {
    $g.DrawImage($src,[Drawing.Rectangle]::new(($ox+$x),($oy+$y),$w,$h),$sx,$sy,$w,$h,[Drawing.GraphicsUnit]::Pixel)
}
# Key drawings: head drop, forepaw spread, reach, neckline, glance, lift
# of the ribcage. A single registration per drawing, never timed limb tracks.
$poses=@(
    @(0,0,0,43,0,0), @(2,0,0,45,0,0), @(4,1,1,47,0,0),
    @(6,1,1,49,0,0), @(8,2,2,51,0,0), @(10,2,2,53,0,0),
    @(12,3,3,55,0,0), @(14,4,3,56,0,0), @(16,5,4,57,0,0),
    @(18,6,4,58,0,0), @(20,6,4,58,0,0), @(22,7,4,58,0,0),
    @(24,7,4,58,0,0), @(25,7,4,58,0,1), @(26,7,4,58,0,0),
    @(16,5,4,57,-1,0), @(16,5,4,57,1,0), @(4,2,3,47,0,0)
)
for($n=0;$n -lt $poses.Count;$n++){
    $drop,$spread,$reach,$neck,$look,$inhale=$poses[$n]
    $ox=100*($n%3)+1 # one pixel of clearance for the left glance
    $oy=104+76*[Math]::Floor($n/3)
    if($n -eq 0){
        Stamp $dog 0 38 64 34 0 38
    } else {
        # The haunches tuck behind the white forefeet. Keep the floor fixed.
        Stamp $dog 10 51 46 20 10 51
        $chest=38+[Math]::Min(12,$drop)-$inhale
        Stamp $dog 15 38 36 (69-$chest) 15 $chest
        # The bib runs into the shadow between the planted toes.
        Oval ($ox+20) ($oy+58) 26 (13+$reach) '4B2C20'
        Oval ($ox+21) ($oy+58) 24 (11+$reach) 'C99C76'
        Stamp $dog 24 48 18 11 24 (57+$reach)
        # Each forefoot has a tapered white sock and original inked toe edge.
        foreach($side in -1,1){
            $left=$side -lt 0
            $x=if($left){19-$spread}else{36+$spread}
            $sx=if($left){19}else{36}
            $top=50+[Math]::Min(10,$drop)
            $base=70+$reach
            for($y=$top;$y -lt $base;$y++){
                $v=$base-$y
                $inset=if($v -gt 12){2}elseif($v -gt 9){1}else{0}
                $shift=[Math]::Floor([Math]::Max(0,$v-7)*$spread/12)
                $dx=$x-$side*$shift
                Stamp $dog ($sx+$inset) (70-$v) (13-2*$inset) 1 ($dx+$inset) $y
            }
        }
        # The shoulder silhouette and the chin meet on the same drawing.
        Stamp $dog 17 38 32 12 17 $chest
    }
    Stamp $face 0 86 64 44 $look $drop
    # Collar, bow and scarf slip behind the cheek as the chin settles.
    # Mask their original pixels against the illustrated head, never scale.
    foreach($part in @(@(90,30,18,4,0),@(120,22,21,-1,22),@(184,30,18,2,44))){
        $sx,$width,$x,$pivot,$slot=$part
        $height=if($sx -eq 120){14}else{20}
        for($v=0;$v -lt $height;$v++){
            for($u=0;$u -lt $width;$u++){
                $y=$neck-$pivot+$v
                $hx=$x+$u-$look
                $hy=$y-$drop
                if($hy -ge 0 -and $hy -lt 44 -and $face.GetPixel($hx,(86+$hy)).A -gt 100){continue}
                if($y -ge 72){continue}
                $sheet.SetPixel(($ox+65+$u),($oy+$slot+$v),$dog.GetPixel(($sx+$u),$v))
            }
        }
    }
}
# Treatment drawings share a fixed cushion baseline.
# Pixel contours from the shoulder to the curled toes. Each pair of
# strings gives the left and right edge of the leg on consecutive rows.
# Edges are offsets from x=14 and x=23 respectively.
$keys=@(
    @(1,'',''),
    @(2,'777766666665555566','566666666666666665'),
    @(2,'77776666555544455','56666666655555554'),
    @(2,'7777666554443334','5666666655444443'),
    @(2,'77766543322223','56666543333332'),
    @(2,'7766543221112','5666543222221'),
    @(2,'776532111123','566543222221')
)
for($k=0;$k -lt $keys.Count;$k++){
    $load,$left,$right=$keys[$k]
    $ox=if($k -eq 6){132-8}else{180+48*($k%2)-8}
    $oy=1+34*[math]::Floor($k/2)-38
    if($k -eq 6){$oy=69-38}
    # Roll the shoulders toward the supporting leg, keeping the hips planted.
    for($y=38;$y -lt 72;$y++){
        $shift=[int][math]::Round($load*[math]::Min(1,[math]::Max(0,(61-$y)/12)))
        Stamp $dog 8 $y (48-$shift) 1 (8+$shift) $y
    }
    if(!$k){continue}
    # Reconstruct the supporting haunch and the soft shaded belly.
    for($y=53;$y -le 70;$y++){
        for($x=19;$x -le 30;$x++){
            $sample=if($x -lt 21 -and $y -ge 60){$x-2}
                    elseif($x -eq 21 -and $y -ge 60){18}
                    else{31+[math]::Min(3,[math]::Abs($x-27))}
            $sheet.SetPixel(($ox+$x),($oy+$y),$dog.GetPixel($sample,$y))
        }
    }
    # Paint the entire leg in one pass so there is no outline at the wrist.
    for($v=0;$v -lt $left.Length;$v++){
        $y=51+$v
        $x0=14+[int]$left.Substring($v,1)
        $x1=23+[int]$right.Substring($v,1)
        $remaining=$left.Length-1-$v
        $sy=if($remaining -le 4){69-$remaining}
            else{51+[int][math]::Round(13*$v/($left.Length-5))}
        for($x=$x0;$x -le $x1;$x++){
            $sx=20+[int][math]::Round(9*($x-$x0)/($x1-$x0))
            $color=$dog.GetPixel($sx,$sy)
            if($v -ge 3 -and ($x -eq $x0 -or $x -eq $x1)){
                $color=$dog.GetPixel(30,65)
            }
            $sheet.SetPixel(($ox+$x),($oy+$y),$color)
        }
    }
}
$dog.Dispose()
$face.Dispose()
Heart 112 89
$g.Dispose()
$sheet.Save("$PSScriptRoot/../assets/sprites/vet.png",[Drawing.Imaging.ImageFormat]::Png)
$sheet.Dispose()
