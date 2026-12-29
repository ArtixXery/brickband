$root = Resolve-Path "$PSScriptRoot\.."; $d = "$root\out\launcher_test"; $env:LRB_PROFILES_DIR = "$d\store"
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public class Shots { public struct Rect { public int L, T, R, B; }
 [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out Rect r);
 [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
 [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint c, uint t);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] public static extern void keybd_event(byte v, byte s, uint f, UIntPtr e); }
'@
[void][Shots]::SetProcessDPIAware()
$p = Start-Process "$d\Brick Band Launcher.exe" -WorkingDirectory $d -PassThru; $null = $p.Handle
if ($p.WaitForExit(4000)) { "exited $($p.ExitCode)"; exit 1 }
$p.Refresh(); $h = $p.MainWindowHandle; $z = [UIntPtr]::Zero
[Shots]::keybd_event(0x12, 0, 0, $z); [void][Shots]::SetForegroundWindow($h); [Shots]::keybd_event(0x12, 0, 2, $z); Start-Sleep -Milliseconds 600
function Key($vk, $n = 1) { for ($i = 0; $i -lt $n; $i++) {
  if ([Shots]::GetForegroundWindow() -ne $h) { Write-Host 'focus lost'; return }
  $c = [byte][Shots]::MapVirtualKey($vk, 0); $x = [int]($vk -ge 0x25 -and $vk -le 0x28); [Shots]::keybd_event($vk, $c, $x, $z); Start-Sleep -Milliseconds 60; [Shots]::keybd_event($vk, $c, 2 + $x, $z); Start-Sleep -Milliseconds 220 } }
function Shot($n) { Start-Sleep -Milliseconds 450; $r = New-Object Shots+Rect; [void][Shots]::GetWindowRect($h, [ref]$r)
  $b = New-Object Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T); $g = [Drawing.Graphics]::FromImage($b); $dc = $g.GetHdc()
  [void][Shots]::PrintWindow($h, $dc, 2); $g.ReleaseHdc($dc); $b.Save("$root\out\launcher_$n.png"); $g.Dispose(); $b.Dispose() }
Shot 'home'
Key 0x28 5; Shot 'home_settings'; Key 0x0D; Shot 'settings'; Key 0x25; Key 0x28; Shot 'graphics'; Key 0x28; Shot 'effects'
Key 0x51; Shot 'controls'; Key 0x51 2; Shot 'achievements'; Key 0x51; Shot 'dlc'; Key 0x1B; Key 0x1B; Shot 'quit'
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force }
