param([int]$Size, [string]$Out)
# Factory Link logo: a handheld panel listing machines (green, yellow, red status lights) with a signal above it,
# in the style of the other mods' logos.
Add-Type -AssemblyName System.Drawing
$bmp = New-Object System.Drawing.Bitmap $Size, $Size
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = 'AntiAlias'
$g.ScaleTransform([float]($Size / 512.0), [float]($Size / 512.0))
function New-Col($a, $r, $gr, $b) { [System.Drawing.Color]::FromArgb($a, $r, $gr, $b) }
function New-Brush($a, $r, $gr, $b) { New-Object System.Drawing.SolidBrush (New-Col $a $r $gr $b) }
function New-RoundRect([float]$x, [float]$y, [float]$w, [float]$h, [float]$r) {
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $r * 2
    $path.AddArc($x, $y, $d, $d, 180, 90)
    $path.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $path.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $path.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    , $path
}

# Background
$rect = New-Object System.Drawing.Rectangle 0, 0, 512, 512
$bg = New-Object System.Drawing.Drawing2D.LinearGradientBrush $rect, (New-Col 255 10 16 32), (New-Col 255 22 30 60), 60
$g.FillRectangle($bg, $rect)

# Signal arcs above the panel
foreach ($arc in @(@(48, 255), @(92, 200), @(136, 140))) {
    $r = $arc[0]
    $pen = New-Object System.Drawing.Pen (New-Col $arc[1] 250 170 60), 22
    $pen.StartCap = 'Round'
    $pen.EndCap = 'Round'
    $g.DrawArc($pen, 256 - $r, 156 - $r, $r * 2, $r * 2, 225, 90)
}
$g.FillEllipse((New-Brush 255 250 170 60), 242, 142, 28, 28)

# The panel: orange frame, dark screen
$g.FillPath((New-Brush 255 214 120 52), (New-RoundRect 84 190 344 290 30))
$g.FillPath((New-Brush 255 250 170 96), (New-RoundRect 84 190 344 26 13))
$g.FillPath((New-Brush 255 24 30 44), (New-RoundRect 106 226 300 232 14))

# List rows: a status light, then a bar for the name and one for the number
$rows = @(
    @(70, 215, 90, 150, 60),
    @(70, 215, 90, 120, 90),
    @(250, 200, 60, 140, 50),
    @(70, 215, 90, 170, 40),
    @(235, 80, 70, 110, 70)
)
for ($i = 0; $i -lt $rows.Count; $i++) {
    $y = 242 + $i * 42
    $row = $rows[$i]
    if ($i % 2 -eq 0) { $g.FillRectangle((New-Brush 255 34 42 60), 114, $y - 4, 284, 36) }
    $g.FillEllipse((New-Brush 255 $row[0] $row[1] $row[2]), 126, $y + 4, 20, 20)
    $g.FillPath((New-Brush 255 205 212 225), (New-RoundRect 160 ($y + 7) $row[3] 14 7))
    $g.FillPath((New-Brush 255 120 130 150), (New-RoundRect (386 - $row[4]) ($y + 7) $row[4] 14 7))
}

$g.Dispose()
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
