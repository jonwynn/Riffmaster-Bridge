param([Parameter(Mandatory)][string]$OutputFile)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$images = [Collections.Generic.List[byte[]]]::new()
$sizes = @(16, 24, 32, 48, 64, 128, 256)
foreach ($n in $sizes) {
    $bmp = [Drawing.Bitmap]::new($n, $n)
    $ctx = [Drawing.Graphics]::FromImage($bmp)
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $brush = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(101,235,192))
    $pen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(8,42,36),4.5)
    $stream = [IO.MemoryStream]::new()
    try {
        $ctx.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $ctx.ScaleTransform($n/60.0, $n/60.0)
        $path.AddBezier(3,15,4,1,55,1,57,15)
        $path.AddBezier(57,15,59,29,40,56,30,56)
        $path.AddBezier(30,56,20,56,1,29,3,15)
        $path.CloseFigure()
        $ctx.FillPath($brush,$path)
        $pen.StartCap = $pen.EndCap = [Drawing.Drawing2D.LineCap]::Round
        $ctx.DrawLine($pen,19,18,19,29)
        $ctx.DrawLine($pen,26,16,26,37)
        $ctx.DrawLine($pen,33,16,33,32)
        $ctx.DrawLine($pen,40,18,40,26)
        $bmp.Save($stream,[Drawing.Imaging.ImageFormat]::Png)
        $images.Add($stream.ToArray())
    } finally {
        $ctx.Dispose(); $bmp.Dispose(); $brush.Dispose(); $pen.Dispose(); $path.Dispose(); $stream.Dispose()
    }
}
$out = [IO.BinaryWriter]::new([IO.File]::Create($OutputFile))
try {
    $out.Write([uint16]0); $out.Write([uint16]1); $out.Write([uint16]$sizes.Count)
    $offset = 6 + 16 * $sizes.Count
    for ($i=0; $i -lt $sizes.Count; $i++) {
        $byte = [byte]($sizes[$i] % 256)
        $out.Write($byte); $out.Write($byte); $out.Write([uint16]0)
        $out.Write([uint16]1); $out.Write([uint16]32)
        $out.Write([uint32]$images[$i].Length); $out.Write([uint32]$offset)
        $offset += $images[$i].Length
    }
    foreach ($bytes in $images) { $out.Write($bytes) }
} finally { $out.Dispose() }
