# Runs the game in a window for a while, saves pictures of its window and shows the log's end:
#   powershell -ExecutionPolicy Bypass -File scripts\run_test.ps1 -Seconds 60 -Every 10 [-GameArgs '--gpu_backend=vulkan']
param([int]$Seconds = 60, [int]$Every = 10, [string[]]$GameArgs = @())
$dir = "$PSScriptRoot\..\out\build\win-amd64-release"
$shots = "$PSScriptRoot\..\out\shots"
New-Item -ItemType Directory -Force $shots | Out-Null
Get-ChildItem $shots -Filter *.png | Remove-Item
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public class Win {
  public struct Rect { public int L, T, R, B; }
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out Rect r);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
'@
[void][Win]::SetProcessDPIAware()
$p = Start-Process "$dir\LRBRecomp.exe" -ArgumentList (@('--fullscreen=false', '--window_width=1280', '--window_height=720') + $GameArgs) -WorkingDirectory $dir -PassThru
$null = $p.Handle
for ($t = $Every; $t -le $Seconds; $t += $Every) {
  if ($p.WaitForExit($Every * 1000)) { "exited by itself before ${t}s, code $($p.ExitCode)"; break }
  $p.Refresh()
  "t=${t}s responding=$($p.Responding) cpu=$([int]$p.CPU)s memory=$([int]($p.WorkingSet64 / 1MB))MB"
  $r = New-Object Win+Rect
  if ($p.MainWindowHandle -ne 0 -and [Win]::GetWindowRect($p.MainWindowHandle, [ref]$r) -and $r.R -gt $r.L) {
    $b = New-Object Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
    $g = [Drawing.Graphics]::FromImage($b); $dc = $g.GetHdc()
    [void][Win]::PrintWindow($p.MainWindowHandle, $dc, 2)
    $g.ReleaseHdc($dc); $b.Save("$shots\{0:000}.png" -f $t); $g.Dispose(); $b.Dispose()
  }
}
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; 'stopped by the test' }
$log = Get-ChildItem "$dir\logs" -Filter *.log | Sort-Object LastWriteTime | Select-Object -Last 1
"--- $($log.FullName)"
Get-Content $log.FullName | Select-Object -Skip 24 | Select-Object -First 25
'...'
Get-Content $log.FullName -Tail 25
