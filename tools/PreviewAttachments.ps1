param([string]$BuildDir = "$PSScriptRoot/../build-splash",[switch]$Bath,[switch]$Vet,[switch]$Walk,[switch]$Training,[switch]$Sleep,[switch]$Games)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName PresentationCore
Add-Type -AssemblyName WindowsBase
$dir=(Resolve-Path $BuildDir).Path
Push-Location $dir
try {
    if ($Games) { & .\GamesTests.exe --preview }
    elseif ($Sleep) { & .\SleepTests.exe --preview }
    elseif ($Training) { & .\TrainingTests.exe --preview }
    elseif ($Walk) { & .\WalkTests.exe --preview }
    elseif ($Vet) { & .\VetTests.exe --preview }
    elseif ($Bath) { & .\BathTests.exe --preview }
    else { & .\AttachmentTests.exe --preview }
    if ($LASTEXITCODE) { throw 'Attachment preview failed' }
} finally { Pop-Location }

$scenes='idle','refusal','kibble','treat','water'
if ($Bath) { $scenes='wash','brush','dry','already-dry' }
if ($Vet) { $scenes='checkup','medicine','treatment','recovery','recovery-1','recovery-2','recovery-3','no-medicine','no-treatment','rested' }
if ($Walk) { $scenes='park','beach','forest','sleepy','right','left' }
if ($Training) { $scenes='sit','down','stay','fetch' }
if ($Sleep) { $scenes='nap','bedtime','wake' }
if ($Games) { $scenes='catch','bone','memory','run' }
foreach ($scene in $scenes) {
    $base=if ($Games) {"games-$scene"} elseif ($Sleep) {"sleep-$scene"} elseif ($Training) {"training-$scene"} elseif ($Walk) {"walk-$scene"} elseif ($Vet) {"vet-$scene"} elseif ($Bath) {"bath-$scene"} else {"attachments-$scene"}
    $strip=if ($Bath -or $Vet -or $Walk -or $Training -or $Sleep -or $Games) {"$base-frames.png"} else {"$base.png"}
    $source=[Windows.Media.Imaging.BitmapImage]::new([Uri](Join-Path $dir $strip))
    $gif=New-Object Windows.Media.Imaging.GifBitmapEncoder
    $cycle=$Walk -and ($scene -in 'right','left')
    $height=if ($cycle) {300} else {160}
    for ($y=0; $y -lt $source.PixelHeight; $y+=$height) {
        $width=if ($Games) {128} else {$source.PixelWidth}
        for ($x=0; $x -lt $source.PixelWidth; $x+=$width) {
            $rect=[Windows.Int32Rect]::new($x,$y,$width,$height)
            $frame=[Windows.Media.Imaging.CroppedBitmap]::new($source,$rect)
            $gif.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($frame))
        }
    }
    # Match the capture interval in the corresponding test.
    $mem=New-Object IO.MemoryStream
    $gif.Save($mem)
    $b=$mem.ToArray()
    $mem.Dispose()
    $controls=[regex]::Matches([Text.Encoding]::GetEncoding(28591).GetString($b),"\x21\xF9\x04....\x00\x2C","Singleline")
    if ($controls.Count -ne $gif.Frames.Count) { throw "Frame count mismatch for $base" }
    $delay=if ($cycle) {3} elseif ($Walk -or $Games) {4} else {6}
    foreach ($m in $controls) { $b[$m.Index+4]=$delay }
    $pos=13
    if ($b[10] -band 128) { $pos+=3*(2 -shl ($b[10] -band 7)) }
    [byte[]]$loop=@(33,255,11)+[Text.Encoding]::ASCII.GetBytes('NETSCAPE2.0')+@(3,1,0,0,0)
    $out=[IO.File]::Create((Join-Path $dir "$base.gif"))
    try {
        $out.Write($b,0,$pos)
        $out.Write($loop,0,$loop.Length)
        $out.Write($b,$pos,$b.Length-$pos)
    } finally { $out.Dispose() }
}
