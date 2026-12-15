$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$imgs=@()
foreach($s in @(16,24,32,48,64,128,256)){
  $b=[System.Drawing.Bitmap]::new($s,$s)
  $g=[System.Drawing.Graphics]::FromImage($b)
  $g.Clear([System.Drawing.Color]::FromArgb(5,19,39))
  $g.SmoothingMode=[System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
  $g.TextRenderingHint=[System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
  $font=[System.Drawing.Font]::new('Consolas',[float]($s*0.43),[System.Drawing.FontStyle]::Bold,[System.Drawing.GraphicsUnit]::Pixel)
  $brush=[System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(108,240,188))
  $fmt=[System.Drawing.StringFormat]::new();$fmt.Alignment='Center';$fmt.LineAlignment='Center'
  $g.DrawString('-0+',$font,$brush,[System.Drawing.RectangleF]::new(0,0,$s,$s),$fmt)
  $m=[IO.MemoryStream]::new();$b.Save($m,[System.Drawing.Imaging.ImageFormat]::Png)
  $imgs+=,[byte[]]$m.ToArray()
  $m.Dispose();$fmt.Dispose();$brush.Dispose();$font.Dispose();$g.Dispose();$b.Dispose()
}
$path=Join-Path $PSScriptRoot 'trit.ico'
$bw=[IO.BinaryWriter]::new([IO.File]::Create($path))
try {
  $bw.Write([uint16]0);$bw.Write([uint16]1);$bw.Write([uint16]$imgs.Count)
  $offset=6+16*$imgs.Count;$sizes=@(16,24,32,48,64,128,256)
  for($i=0;$i -lt $imgs.Count;$i++){
    $s=$sizes[$i]%256
    $bw.Write([byte]$s);$bw.Write([byte]$s);$bw.Write([byte]0);$bw.Write([byte]0)
    $bw.Write([uint16]1);$bw.Write([uint16]32);$bw.Write([uint32]$imgs[$i].Length);$bw.Write([uint32]$offset)
    $offset+=$imgs[$i].Length
  }
  foreach($data in $imgs){$bw.Write([byte[]]$data)}
} finally {$bw.Dispose()}
