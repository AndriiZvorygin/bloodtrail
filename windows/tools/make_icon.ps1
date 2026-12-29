# Cuts the rendered sheet into res/icon.ico: 32-bit bitmaps, with a PNG for the 256 size.
param([string]$Sheet,[string]$Out)
Add-Type -AssemblyName System.Drawing
$src=[Drawing.Bitmap]::FromFile($Sheet); $sizes=16,20,24,32,40,48,64,128,256; $x=0; $parts=@()
foreach($s in $sizes){ $ms=New-Object IO.MemoryStream
  $c=$src.Clone((New-Object Drawing.Rectangle -ArgumentList $x,0,$s,$s),[Drawing.Imaging.PixelFormat]::Format32bppArgb); $x+=$s
  if($s -eq 256){$c.Save($ms,[Drawing.Imaging.ImageFormat]::Png)}else{
    $w=New-Object IO.BinaryWriter $ms; $w.Write([int]40);$w.Write([int]$s);$w.Write([int]($s*2));$w.Write([int16]1);$w.Write([int16]32);1..6|%{$w.Write([int]0)}
    for($y=$s-1;$y -ge 0;$y--){for($q=0;$q -lt $s;$q++){$w.Write([int]$c.GetPixel($q,$y).ToArgb())}}
    $w.Write((New-Object byte[] ([int]([math]::Ceiling($s/32)*4*$s)))) }
  $parts+=,$ms.ToArray() }
$o=New-Object IO.MemoryStream; $w=New-Object IO.BinaryWriter $o; $w.Write([int16]0);$w.Write([int16]1);$w.Write([int16]$sizes.Count); $at=6+16*$sizes.Count
for($i=0;$i -lt $sizes.Count;$i++){$b=[byte]($sizes[$i]%256);$w.Write($b);$w.Write($b);$w.Write([int16]0);$w.Write([int16]1);$w.Write([int16]32);$w.Write([int]$parts[$i].Length);$w.Write([int]$at);$at+=$parts[$i].Length}
foreach($q in $parts){$w.Write([byte[]]$q)}; [IO.File]::WriteAllBytes($Out,$o.ToArray()); "$($o.Length) bytes, corner alpha $($src.GetPixel(0,0).A)"
