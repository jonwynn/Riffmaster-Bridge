#requires -Version 7.2
param([Parameter(Mandatory)][string]$Directory)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
# Use the largest PNG in the app icon for both wizard sizes.
$stream = [IO.BinaryReader]::new([IO.File]::OpenRead((Join-Path $Directory 'bridge.ico')))
try {
    if ($stream.ReadUInt16() -ne 0 -or $stream.ReadUInt16() -ne 1) {throw 'Expected the bridge application icon.'}
    $count = $stream.ReadUInt16()
    $stream.BaseStream.Position = 6 + 16*($count-1) + 8
    $length = $stream.ReadUInt32()
    $stream.BaseStream.Position = $stream.ReadUInt32()
    $icon = $stream.ReadBytes($length)
} finally { $stream.Dispose() }
$memory = [IO.MemoryStream]::new($icon)
$mark = [Drawing.Bitmap]::FromStream($memory)
$small = [Drawing.Bitmap]::new(220,220)
$badge = [Drawing.Graphics]::FromImage($small)
$panel = [Drawing.Bitmap]::new(656,1256)
$graphics = [Drawing.Graphics]::FromImage($panel)
$background = [Drawing.Drawing2D.LinearGradientBrush]::new(
    [Drawing.Rectangle]::new(0,0,656,1256),[Drawing.Color]::FromArgb(19,42,53),[Drawing.Color]::FromArgb(12,17,27),90.0)
$lane = [Drawing.Pen]::new([Drawing.Color]::FromArgb(40,84,93),1.0)
$line = [Drawing.Pen]::new([Drawing.Color]::FromArgb(30,63,74),0.6)
try {
    $badge.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $badge.DrawImage($mark,20,20,180,180)
    $small.Save((Join-Path $Directory 'pick.png'),[Drawing.Imaging.ImageFormat]::Png)
    $graphics.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $graphics.FillRectangle($background,0,0,656,1256)
    $graphics.ScaleTransform(4.0,4.0)
    $colors = @('#69edab','#ff8088','#ffdf70','#6ab5ff','#ffab62')
    foreach ($n in -2..2) {
        $graphics.DrawLine($lane,[float](82+1.2*$n),127.0,[float](82+43*$n),320.0)
    }
    foreach ($y in 154,163,175,191,213,244,288) {
        $span = ($y - 127) * 0.464
        $graphics.DrawLine($line,[float](82-$span),[float]$y,[float](82+$span),[float]$y)
    }
    $graphics.DrawImage($mark,40,58,84,84)
    foreach ($n in -2..2) {
        $brush = [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($colors[$n+2]))
        try {
            $x = [float](82 + 26.55*$n)
            $graphics.FillEllipse($brush,($x-8.0),238.0,16.0,12.0)
        } finally { $brush.Dispose() }
    }
    $panel.Save((Join-Path $Directory 'panel.png'),[Drawing.Imaging.ImageFormat]::Png)
} finally {
    $background.Dispose(); $lane.Dispose(); $line.Dispose()
    $graphics.Dispose(); $panel.Dispose(); $badge.Dispose(); $small.Dispose()
    $mark.Dispose(); $memory.Dispose()
}
