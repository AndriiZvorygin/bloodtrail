# Folder sizes, startup entries and device history against PowerShell. Read-only.
param([Parameter(Mandatory)][string]$Exe)
$ErrorActionPreference='SilentlyContinue'
[Console]::OutputEncoding=[Text.Encoding]::UTF8
$t=& $Exe --tsv | % { ,($_ -split "`t") }
'{0,-34} {1,16} {2,16} {3,9} {4,9}' -f 'FOLDER, bytes','BLOOD TRAIL','POWERSHELL','files bt','files ps'
$pool=[runspacefactory]::CreateRunspacePool(1,6);$pool.Open()
$jobs=foreach($r in ($t | ? { $_[0] -eq 'junk' -and $_[6] })){
  $s=[powershell]::Create();$s.RunspacePool=$pool
  [void]$s.AddScript({param($p) $n=0L;$c=0; Get-ChildItem -LiteralPath $p -Recurse -Force -File -EA SilentlyContinue | % { $n+=$_.Length;$c++ }; "$n $c"}).AddArgument($r[6])
  [pscustomobject]@{r=$r;s=$s;h=$s.BeginInvoke()} }
foreach($j in $jobs){ $v=([string]$j.s.EndInvoke($j.h)) -split ' '; $r=$j.r
  $dif=[double]$r[3]-[double]$v[0]
  '{0,-34} {1,16} {2,16} {3,9} {4,9}  {5}' -f ($r[2]),$r[3],$v[0],$r[4],$v[1],$(if($dif -eq 0 -and $r[5] -eq '0'){'ok'}elseif($r[5] -ne '0'){"$($r[5]) folders denied; diff $dif"}else{"MISMATCH $dif bytes"}) }
$n=0L;$c=0; $sid=[Security.Principal.WindowsIdentity]::GetCurrent().User.Value
Get-PSDrive -PSProvider FileSystem | % { $d="$($_.Root)`$Recycle.Bin\$sid"; if(Test-Path -LiteralPath $d){ Get-ChildItem -LiteralPath $d -Force | ? Name -like '$R*' | % { $c++; if($_.PSIsContainer){ $n+=(Get-ChildItem -LiteralPath $_.FullName -Recurse -Force -File | Measure-Object Length -Sum).Sum } else { $n+=$_.Length } } } }
$rb=$t | ? { $_[0] -eq 'junk' -and $_[1] -eq 'Recycle bin' }; $rb=@($rb)
$q=($t | ? { $_[0] -eq 'junk' -and !$_[6] })
'{0,-34} {1,16} {2,16} {3,9} {4,9}' -f 'Recycle bin',($q[3]),$n,($q[4]),$c
"`nSTARTUP: names BLOOD TRAIL has / PowerShell (Win32_StartupCommand) has"
$b=@($t | ? { $_[0] -eq 'start' -and $_[2] -ne 'Store app' } | % { $_[1] } | sort)
$w=@(Get-CimInstance Win32_StartupCommand | ? { $_.User -notmatch 'NT AUTHORITY|NT SERVICE' } | % { $_.Name } | sort)
"bt $($b.Count)  ps $($w.Count)"; Compare-Object $b $w | % { "  $($_.SideIndicator) $($_.InputObject)" }
"`nMIC AND CAMERA: newest use per PowerShell, desktop apps"
foreach($d in 'microphone','webcam'){ Get-ChildItem "HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\$d\NonPackaged" | % { $s=(Get-ItemProperty $_.PSPath).LastUsedTimeStop; if($s){ [pscustomobject]@{d=$d;exe=($_.PSChildName -split '#')[-1];h=((Get-Date).ToFileTime()-$s)/36e9} } } | sort h | select -First 7 | % { '  {0,-11} {1,-28} {2,8:N1} h ago = {3} d' -f $_.d,$_.exe,$_.h,[int][math]::Floor($_.h/24) } }

