# Runs the game with user data of its own and scripted buttons, and saves a picture of its window every few seconds. It
# needs neither the keyboard nor the window in front:
#   powershell -ExecutionPolicy Bypass -File scripts\game_shots.ps1 -Name vk -Press '13:start 4:start 4:a' -From 20 -Every 4 -Until 50 -GameArgs '--native_x_renderer=true'
# Pictures: out\shots\<Name>_<seconds>.png
param([string]$Name = 'game', [string]$Press = '', [int]$From = 8, [int]$Every = 4, [int]$Until = 20, [string]$GameArgs = '', [string]$Data = 'out/testdata', [string]$Size = '1280x720', [string]$Program = '')
$root = (Resolve-Path "$PSScriptRoot\..").Path; $d = "$root\out\build\win-amd64-release"; if ($Program) { $d = $Program }
New-Item -ItemType Directory -Force "$root\out\shots" | Out-Null
Get-ChildItem "$root\out\shots" -Filter "${Name}_*.png" | Remove-Item
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public class GS { public struct Rect { public int L, T, R, B; }
 [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out Rect r);
 [DllImport("user32.dll")] public static extern bool SetProcessDPIAware(); }
'@
[void][GS]::SetProcessDPIAware()
$w, $hh = $Size -split 'x'; $full = "$root/$Data" -replace '\\', '/'
$list = @('--fullscreen=false', "--window_width=$w", "--window_height=$hh", '--mnk_mode=true', "--user_data_root=$full", "--profile_root=$full/profile", "`"--lrb_test_input=$Press`"") + ($GameArgs -split ' ' | Where-Object { $_ })
$p = Start-Process "$d\LRBRecomp.exe" -ArgumentList $list -WorkingDirectory $d -PassThru; $null = $p.Handle
$clock = [Diagnostics.Stopwatch]::StartNew()
for ($t = $From; $t -le $Until; $t += $Every) {
  if ($p.WaitForExit([Math]::Max(1, [int]($t * 1000 - $clock.ElapsedMilliseconds)))) { "exited by itself before ${t}s, code $($p.ExitCode)"; break }
  $p.Refresh(); $h = $p.MainWindowHandle; $r = New-Object GS+Rect
  if (-not [GS]::GetWindowRect($h, [ref]$r)) { continue }
  $b = New-Object Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T); $g = [Drawing.Graphics]::FromImage($b); $dc = $g.GetHdc()
  [void][GS]::PrintWindow($h, $dc, 2); $g.ReleaseHdc($dc); $b.Save("$root\out\shots\${Name}_{0:000}.png" -f $t); $g.Dispose(); $b.Dispose()
}
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force }
"log: " + (Get-ChildItem "$d\logs" -Filter lrb_*.log | Sort-Object Name | Select-Object -Last 1).FullName
