# Editable native pixel shapes. Atlas positions are mirrored in BathView.h.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$sheet=[Drawing.Bitmap]::new(192,96)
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
# Enamel tub and porcelain feet
foreach($x in 12,76){Soft $x 24 12 9 $ink; Soft ($x+1) 25 10 7 'DDF4F6'}
for($i=0;$i -lt 26;$i++){
    $gap=4+[Math]::Floor($i*$i/56)
    Rect $gap ($i+4) (100-2*$gap) 1 '204865'
    if($i -lt 24){
        Rect ($gap+2) ($i+4) (96-2*$gap) 1 '269CC1'
        if($i -lt 20){Rect ($gap+5) ($i+4) (90-2*$gap) 1 '59D7EA'}
        if($i -lt 14){Rect ($gap+8) ($i+4) 3 1 'ACFAFF'}
    }
}
Soft 0 0 100 9 '204865'; Soft 1 1 98 7 'ACDDE9'; Soft 2 1 96 5 $white
Oval 45 17 10 7 $white
foreach($x in 42,46,51,55){Oval $x $(if($x -eq 42 -or $x -eq 55){15}else{12}) 3 4 $white}
# Back lip, water and mat
Oval 0 34 100 15 $blue; Oval 1 35 98 13 $white; Oval 4 37 92 11 '53B8D3'
Oval 0 50 92 10 '7DEBF5'; Rect 8 54 16 1 $white; Rect 67 53 13 1 $white
Oval 0 61 108 22 'BB6061'; Oval 1 62 106 20 'FF9D98'; Oval 6 64 96 15 'FFD7BE'
# Shampoo pump
Soft 106 4 10 6 $ink; Rect 107 5 8 4 'FECE51'
Rect 109 1 3 5 $ink; Rect 108 0 10 2 $ink
Soft 103 8 16 16 $ink; Soft 104 9 14 14 'CB4566'; Soft 105 9 12 12 $pink
Rect 106 11 2 4 $white; Oval 108 13 7 6 'FFEDAF'; Rect 110 14 3 4 'F6853D'
# Paddle brush
for($i=0;$i -lt 11;$i++){Soft (122+$i) (18-$i) 6 6 $ink}
for($i=0;$i -lt 10;$i++){Rect (124+$i) (19-$i) 3 3 'FFA35A'}
Oval 129 1 16 16 $ink; Oval 130 2 14 14 'D57634'
Oval 130 1 15 13 $ink; Oval 131 2 13 11 $pink; Oval 132 3 9 5 'FFC6CB'
foreach($x in 133,137,141){Rect $x 6 1 2 'B83655'; Rect ($x+1) 9 1 2 'B83655'}
# Folded terry towel
Soft 149 3 22 18 $ink; Soft 150 4 20 16 'E68B30'; Soft 150 4 18 13 'FFCF54'
Rect 151 7 17 2 $white; Rect 151 14 17 1 $white; Rect 153 5 10 1 'FFF29A'
Rect 166 10 1 6 'E68B30'
# Bubble, droplet, four point glint
Oval 104 27 11 11 $blue; Oval 105 28 9 9 '90E8FA'; Oval 106 28 7 7 'D4FBFE'
Rect 106 30 3 2 $white; Rect 110 34 2 1 $white
Oval 117 30 6 6 $blue; Oval 118 30 4 5 '53D3FA'; Rect 119 27 2 4 $blue; Rect 119 29 2 4 'AAFAFF'; Rect 118 32 2 2 $white
Oval 129 26 3 11 'FD9D23'; Oval 125 30 11 3 'FD9D23'; Oval 128 29 5 5 'FFDA34'
Rect 130 28 1 7 $white; Rect 127 31 7 1 $white
# Foam bank
foreach($pass in 0,1,2){
    $color=@('459AC3','B1E9FD','FFFFFF')[$pass]
    foreach($part in @(@(137,32,10),@(143,27,15),@(154,31,11))){
        Oval ($part[0]+$pass) ($part[1]+[Math]::Min(1,$pass)) ($part[2]-2*$pass) ($part[2]-2*$pass) $color
    }
}
# Shower and rubber duck
Rect 128 47 16 5 $ink; Rect 128 48 16 3 '93AACC'
Oval 108 44 24 13 $ink; Oval 109 45 22 11 '92B1CC'; Oval 111 45 14 6 $white
Soft 107 52 26 6 $ink; Rect 109 53 22 3 'CADBE7'
foreach($x in 111,115,119,123,127){Rect $x 55 2 2 '43688C'}
Oval 147 51 18 10 $ink; Oval 148 52 16 8 'FFB423'; Oval 147 44 12 12 $ink
Oval 148 45 10 10 'FFDB31'; Rect 150 48 2 2 $ink; Rect 144 51 6 3 'F87730'; Oval 154 53 8 4 'FFEA62'
# Shelf, bottles and folded linens
Soft 110 82 35 5 $ink; Rect 111 83 33 2 'EA9851'
foreach($x in 112,122){
    Rect ($x+2) 68 5 4 $ink; Soft $x 71 9 11 $ink; Soft ($x+1) 72 7 9 $(if($x -eq 112){'29BDAE'}else{'FF8095'})
    Rect ($x+2) 75 5 4 $white
}
Soft 132 74 12 8 $ink; Rect 133 75 10 3 'FFD051'; Rect 133 79 10 2 $white
# Damp locks, fluffed tufts and muddy specks
foreach($i in 0,1,2){
    $x=150+4*$i
    Oval $x 67 4 (7-$i) '603B30'; Rect ($x+1) 68 2 (4-$i) '905942'
    Oval $x (81-$i) 5 6 'B96E39'; Rect ($x+1) (81-$i) 2 4 'FFE8BF'
}
Oval 168 68 5 4 '98542F'; Oval 174 66 3 3 'A76137'; Oval 173 72 2 2 '80503A'
# Falling water streak
Rect 176 2 4 9 '439ED1'; Rect 177 0 2 12 '83EAFF'; Rect 177 2 1 7 'FFFFFF'
$g.Dispose()
$sheet.Save("$PSScriptRoot/../assets/sprites/bath.png",[Drawing.Imaging.ImageFormat]::Png)
$sheet.Dispose()
