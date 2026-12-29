# Pictures of the first run, from a game's folder to its installation: out/install_*.png. The keys go to its window only, brought to the front once.
param([string]$Program, [string]$Game, [string]$Folder, [int]$Limit = 150, [switch]$Cancel)
$root = Resolve-Path "$PSScriptRoot\.."; $d = $Program; $env:LRB_PROFILES_DIR = "$root\out\install_profiles"
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public class Shots { public struct Rect { public int L, T, R, B; }
 [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out Rect r);
 [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
 [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint c, uint t);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
 [DllImport("user32.dll")] public static extern void keybd_event(byte v, byte s, uint f, UIntPtr e); }
'@
[void][Shots]::SetProcessDPIAware()
$p = Start-Process "$d\Brick Band Launcher.exe" -ArgumentList "--launcher_game=`"$Game`"", "--launcher_folder=`"$Folder`"" -WorkingDirectory $d -PassThru; $null = $p.Handle
if ($p.WaitForExit(4000)) { "exited $($p.ExitCode)"; exit 1 }
$p.Refresh(); $h = $p.MainWindowHandle; $z = [UIntPtr]::Zero
function Key($vk) { $c = [int64][Shots]::MapVirtualKey($vk, 0); if ($vk -ge 0x25 -and $vk -le 0x28) { $c += 0x100 }
  [void][Shots]::PostMessageW($h, 0x100, [IntPtr]$vk, [IntPtr](($c -shl 16) + 1)); Start-Sleep -Milliseconds 80
  [void][Shots]::PostMessageW($h, 0x101, [IntPtr]$vk, [IntPtr](($c -shl 16) + 0xC0000001L)); Start-Sleep -Milliseconds 250 }
function Shot($n) { if ($p.HasExited) { Write-Host "closed before $n"; exit 1 }; Start-Sleep -Milliseconds 450; $r = New-Object Shots+Rect; [void][Shots]::GetWindowRect($h, [ref]$r)
  $b = New-Object Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T); $g = [Drawing.Graphics]::FromImage($b); $dc = $g.GetHdc()
  [void][Shots]::PrintWindow($h, $dc, 2); $g.ReleaseHdc($dc); $b.Save("$root\out\install_$n.png"); $g.Dispose(); $b.Dispose() }
[Shots]::keybd_event(0x12, 0, 0, $z); [void][Shots]::SetForegroundWindow($h); [Shots]::keybd_event(0x12, 0, 2, $z); Start-Sleep -Milliseconds 500  # it takes no keys behind another window
Shot '1_welcome'; Key 0x0D; Shot '2_game'; Key 0x0D; Shot '3_location'
# The switch above the buttons, off: a test leaves no shortcuts.
Key 0x26; Key 0x0D; Shot '3b_no_shortcuts'; Key 0x28; Key 0x0D
Start-Sleep 3; if (-not (Test-Path $Folder)) { Shot "not_started"; Stop-Process -Id $p.Id -Force; "the installation did not start"; exit 1 }
if ($Cancel) { Start-Sleep 7; Shot "cancel_before"; Key 0x1B; Start-Sleep 2; Shot "cancel_after"; Stop-Process -Id $p.Id -Force; "folder left: $(Test-Path $Folder)"; exit }
$t = [Diagnostics.Stopwatch]::StartNew(); $n = 0
while (-not (Test-Path "$Folder\lrb_game.txt") -and $t.Elapsed.TotalSeconds -lt $Limit) { if ($n % 8 -eq 0 -and $n -le 24) { Shot "4_install_$($n / 8)" }; $n++; Start-Sleep 1 }
"installed after $([int]$t.Elapsed.TotalSeconds) s"; Start-Sleep 1; Shot '5_ready'; Key 0x0D; Shot '6_done'
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force }
