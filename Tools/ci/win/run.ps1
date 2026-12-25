# run.ps1 TEST... : starts the finished game on the build machine.  play = the autopilot walks through the whole game without
# a picture, views:LEVELS = pictures by the software renderer of Windows (WARP), start = the ordinary start by the file in the root,
# keys = the ordinary start, then real key presses and mouse movements with pictures of the screen
param([string[]]$Tests)
$ErrorActionPreference = 'Continue'; $ProgressPreference = 'SilentlyContinue'
$T0 = Get-Date; function Say($t) { "=== [{0:N0} s] {1}" -f ((Get-Date) - $T0).TotalSeconds, $t }
$Game = 'D:\game\The Object'; $Out = 'D:\to\out'; $Exe = "$Game\TheObject\Binaries\Win64\TheObject-Win64-Shipping.exe"
$Saved = "$env:LOCALAPPDATA\TheObject\Saved"; $Fail = 0
function Log-Of([string]$Name) {
  $l = Get-ChildItem -Recurse "$Saved\Logs", "$Game\TheObject\Saved\Logs" -Filter *.log -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1
  if (-not $l) { "no log file"; Get-ChildItem -Recurse "$env:LOCALAPPDATA\TheObject", "$Game\TheObject\Saved" -ErrorAction SilentlyContinue | Select-Object -First 20 | ForEach-Object FullName; return }
  Copy-Item $l.FullName "$Out\$Name.log"
  Get-Content "$Out\$Name.log" | Where-Object { $_ -notmatch 'LogStreaming: Error|NavigationSystem|foreign component' } | Select-String -Pattern 'TORUN|LogAudio|LogTheObject|LogD3D11RHI|Error|Fatal|Assertion|LogInit: (OS|CPU|Build|Display)' | Select-Object -First 90 | ForEach-Object { $s = $_.Line; $s.Substring(0, [Math]::Min(260, $s.Length)) }
}
function Desktop {
  Add-Type -AssemblyName System.Drawing, System.Windows.Forms
  Add-Type @'
using System; using System.Runtime.InteropServices; using System.Threading;
public static class Hand {
  [DllImport("user32.dll")] static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] static extern void mouse_event(uint flags, int dx, int dy, uint data, UIntPtr extra);
  [DllImport("user32.dll")] static extern uint MapVirtualKey(uint code, uint type);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr w);
  public static void Key(int vk, int ms) { byte s = (byte)MapVirtualKey((uint)vk, 0); keybd_event((byte)vk, s, 0, UIntPtr.Zero); Thread.Sleep(ms); keybd_event((byte)vk, s, 2, UIntPtr.Zero); }
  public static void Move(int dx, int dy, int n) { for (int i = 0; i < n; ++i) { mouse_event(1, dx, dy, 0, UIntPtr.Zero); Thread.Sleep(100); } }
}
'@
}
function Shot([string]$Name) {
  New-Item -ItemType Directory -Force "$Out\views" | Out-Null
  $r = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $b = New-Object Drawing.Bitmap $r.Width, $r.Height; $g = [Drawing.Graphics]::FromImage($b)
  $g.CopyFromScreen($r.X, $r.Y, 0, 0, $b.Size); $b.Save("$Out\views\screen_$Name.png"); $g.Dispose(); $b.Dispose()
}
foreach ($t in $Tests) {
  Say $t; $name = $t.Split(':')[0]; Remove-Item -Recurse -Force "$Saved\Logs" -ErrorAction SilentlyContinue
  switch -Wildcard ($t) {
    'play' { $a = '-nullrhi -nosound -TORun=play -TOSpeed=12 -unattended -NoLogTimes'; $limit = 600; $file = $Exe }
    'views*' { New-Item -ItemType Directory -Force "$Out\views" | Out-Null; $l = $t.Substring(5).TrimStart(':')
      $a = "-AllowSoftwareRendering -d3d11 -TORun=views $(if ($l) { "-TOLevels=$l" }) -TOOut=$Out\views -windowed -ResX=960 -ResY=540 -ForceRes -nosound -unattended -NoLogTimes"; $limit = 1200; $file = $Exe }
    'keys' { Desktop; $a = '-AllowSoftwareRendering -NoLogTimes'; $limit = 70; $file = "$Game\The Object.exe" }
    'start' { $a = '-AllowSoftwareRendering -windowed -ResX=960 -ResY=540 -ForceRes -NoLogTimes'; $limit = 90; $file = "$Game\The Object.exe" }
  }
  $p = Start-Process -FilePath $file -ArgumentList $a -PassThru
  $null = $p.Handle # without it the exit code is lost
  if ($name -eq 'keys') {
    Start-Sleep -Seconds $limit
    $g = Get-Process -Name 'TheObject-Win64-Shipping' -ErrorAction SilentlyContinue
    if ($g) {
      "window: '{0}'" -f $g.MainWindowTitle; [Hand]::SetForegroundWindow($g.MainWindowHandle) | Out-Null; Start-Sleep 2; Shot '1_title'
      [Hand]::Key(0x0D, 700); Start-Sleep 25; Shot '2_begin'
      [Hand]::Key(0x57, 12000); Start-Sleep 1; Shot '3_forward'
      [Hand]::Move(24, 0, 20); Start-Sleep 2; Shot '4_turned'
      [Hand]::Key(0x48, 700); Start-Sleep 3; Shot '5_hint'
      [Hand]::Key(0x09, 700); Start-Sleep 3; Shot '6_map'; [Hand]::Key(0x09, 700); Start-Sleep 2
      [Hand]::Key(0x1B, 700); Start-Sleep 3; Shot '7_pause'
      $g.Refresh(); $code = if ($g.HasExited) { 1 } else { 0 }; Stop-Process -Id $g.Id -Force -ErrorAction SilentlyContinue
      Get-ChildItem -Recurse "$Saved" -File | Select-Object -First 20 | ForEach-Object { "{0,9}  {1}" -f $_.Length, $_.FullName }
    } else { 'the game does not run'; $code = 1 }
  } elseif ($name -eq 'start') {
    # the starter leaves at once, the game itself has to stay
    Start-Sleep -Seconds $limit
    $g = Get-Process -Name 'TheObject-Win64-Shipping' -ErrorAction SilentlyContinue
    if ($g) { "the game runs, {0:N0} MB" -f ($g.WorkingSet64 / 1MB); $code = 0; Stop-Process -Id $g.Id -Force } else { 'the game does not run'; $code = 1 }
  } elseif ($p.WaitForExit($limit * 1000)) { $code = $p.ExitCode } else { Stop-Process -Id $p.Id -Force; $code = 'time' }
  Say "exit code $code"
  Log-Of $name
  $lost = @(Get-Content "$Out\$name.log" -ErrorAction SilentlyContinue | Select-String 'Missing global shader|Failed to find shader|Missing shader')
  if ($lost.Count) { "missing shaders: $($lost.Count)"; $lost | Select-Object -First 60 | ForEach-Object { $_.Line }; $code = 'shaders' }
  if ("$code" -ne '0') {
    $Fail = 1; if (Test-Path "$Out\$name.log") { Get-Content "$Out\$name.log" -Tail 25 }
    Get-ChildItem -Recurse "$Saved\Crashes" -Filter *.xml -ErrorAction SilentlyContinue | Select-Object -First 1 | ForEach-Object { Get-Content $_.FullName | Select-String 'ErrorMessage|CallStack|CrashType' | Select-Object -First 8 }
    Get-WinEvent -FilterHashtable @{LogName = 'Application'; Level = 2; StartTime = $T0 } -ErrorAction SilentlyContinue | Select-Object -First 3 | ForEach-Object Message
  }
}
Get-ChildItem "$Out\views" -ErrorAction SilentlyContinue | ForEach-Object { "{0,10}  {1}" -f $_.Length, $_.Name }
exit $Fail
