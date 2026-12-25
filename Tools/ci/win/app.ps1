# app.ps1 : after build.ps1 and with the cooked content in win-content. Makes the folder of the game in D:\game\The Object
param([string]$Version = 'v0.0.0')
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$T0 = Get-Date; function Say($t) { "=== [{0:N0} s] {1}" -f ((Get-Date) - $T0).TotalSeconds, $t }
$Repo = (Get-Location).Path; $Root = 'D:\to'; $Game = 'D:\game\The Object'; $Out = "$Root\out"
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
Say 'files'
python "$Repo\Tools\ci\win\app.py" $Root "$Repo\win-content" $Repo $Game "$vs\VC\Redist\MSVC\14.29.30133\x64\Microsoft.VC142.CRT"
if ($LASTEXITCODE -ne 0) { throw 'files' }
Say 'starter'
$n = (($Version -replace '[^0-9.]', '').Split('.') + '0', '0', '0', '0')[0..3] -join ','
$w = "$Root\starter"; New-Item -ItemType Directory -Force $w | Out-Null; Copy-Item "$Repo\Build\Windows\*" $w
@"
call "$vs\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "$w"
rc /nologo /dTO_VERSION=$n /fo starter.res launcher.rc || exit /b 1
cl /nologo /utf-8 /O1 /MT /W4 /DUNICODE /D_UNICODE launcher.cpp starter.res /Fe:starter.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:NO user32.lib || exit /b 1
"@ | Set-Content -Encoding ascii "$w\make.cmd"
cmd /c "$w\make.cmd"; if ($LASTEXITCODE -ne 0) { throw 'starter' }
Copy-Item "$w\starter.exe" "$Game\The Object.exe"
Say 'libraries of the program'
# every library that the program asks for at its start must be part of Windows 10 or lie beside it
$system = 'kernel32 user32 gdi32 advapi32 shell32 ole32 oleaut32 ws2_32 winmm imm32 version dxgi d3d11 setupapi psapi iphlpapi crypt32 bcrypt rpcrt4 netapi32 userenv wininet winhttp shlwapi comdlg32 comctl32 wsock32 powrprof hid dwmapi uxtheme avrt mf mfplat mfreadwrite mfuuid propsys d3dcompiler_47 dsound dinput8 wtsapi32 ntdll dbghelp secur32 usp10 msvcrt cfgmgr32 wldap32 normaliz opengl32 xinput9_1_0 xinput1_4 d3d9 d3d12 gdiplus wintrust mmdevapi'.Split(' ')
$bin = "$Game\TheObject\Binaries\Win64"
$dumpbin = (Get-ChildItem "$vs\VC\Tools\MSVC\14.29.30133\bin\Hostx64\x64\dumpbin.exe").FullName
$bad = 0
foreach ($f in @("$bin\TheObject-Win64-Shipping.exe") + (Get-ChildItem -Recurse "$Game" -Filter *.dll | ForEach-Object FullName)) {
  $late = $false
  foreach ($l in (& $dumpbin /nologo /dependents $f)) {
    if ($l -match 'delay load') { $late = $true }
    if ($l -match '^\s+(\S+)\.dll\s*$') {
      $d = $Matches[1].ToLower()
      if ($d -like 'api-ms-win-*' -or $d -like 'ext-ms-*' -or $system -contains $d) { continue }
      $found = (Test-Path "$bin\$d.dll") -or (Get-ChildItem -Recurse $Game -Filter "$d.dll" | Select-Object -First 1)
      if (-not $found) { "{0} needs {1}.dll{2}" -f (Split-Path -Leaf $f), $d, $(if ($late) { ' (only when used)' } else { $bad++; ' - MISSING' }) }
    }
  }
}
"missing libraries: $bad"
Say 'done'
if ($bad) { exit 1 }
