# build.ps1 : compiles the shader worker and the game on a Windows machine. The whole tree lives in D:\to and is kept between
# the runs, so later runs only compile what has changed.   Tools/ci/win/build.txt names the parts: worker game
param([string[]]$Parts)
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$T0 = Get-Date; function Say($t) { "=== [{0:N0} s] {1}" -f ((Get-Date) - $T0).TotalSeconds, $t }
$Repo = (Get-Location).Path; $Root = 'D:\to'; $UE = "$Root\UE"; $P = "$Root\TheObject"; $Out = "$Root\out"
New-Item -ItemType Directory -Force $Root, $Out | Out-Null
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
function Native { param([string]$Exe, [string[]]$A) & $Exe @A; if ($LASTEXITCODE -ne 0) { throw "$Exe failed: $LASTEXITCODE" } }

if (-not (Test-Path "$UE\ready.txt")) {
  Say 'engine sources'
  $a = [Convert]::ToBase64String([Text.Encoding]::ASCII.GetBytes("x-access-token:$env:GH_TOKEN")); "::add-mask::$a"
  $env:GIT_TERMINAL_PROMPT = '0'; $env:GIT_CONFIG_COUNT = '1'; $env:GIT_CONFIG_KEY_0 = 'http.https://github.com/.extraheader'; $env:GIT_CONFIG_VALUE_0 = "AUTHORIZATION: basic $a"
  Native git @('clone', '-q', '--depth=1', '--single-branch', '--no-checkout', '--branch', '4.27.2-release', 'https://github.com/EpicGames/UnrealEngine.git', $UE)
  Push-Location $UE
  Native git @('config', 'core.autocrlf', 'false'); Native git @('config', 'core.longpaths', 'true'); Native git @('config', 'core.sparseCheckout', 'true')
  @('/*', '!/Samples', '!/Templates', '!/FeaturePacks', '!/Engine/Documentation', '!/Engine/Extras', '!/Engine/Content', '!/Engine/Plugins', '!/Engine/Source/ThirdParty/llvm') -join "`n" | Set-Content -NoNewline .git/info/sparse-checkout
  Native git @('checkout', '-q', '4.27.2-release'); Pop-Location
  $env:GIT_CONFIG_COUNT = '0'
  Remove-Item -Recurse -Force "$UE\.git"; New-Item -ItemType Directory -Force "$UE\Engine\Plugins" | Out-Null
  Say 'libraries'
  New-Item -ItemType Directory -Force "$Root\manifest" | Out-Null
  Native gh @('release', 'download', '4.27.2-release', '--repo', 'EpicGames/UnrealEngine', '--pattern', 'Commit.gitdeps.xml', '--dir', "$Root\manifest", '--clobber')
  Native python @("$Repo\Tools\ci\mac\gitdeps.py", "$Root\manifest\Commit.gitdeps.xml", $UE, "$Repo\Tools\ci\win\deps.txt")
  Native python @("$Repo\Tools\ci\win\fix_engine.py", $UE)
  Copy-Item "$Repo\Tools\ci\win\deps.txt" "$Root\manifest\deps.txt"
  # old time stamps: everything made from now on is newer
  Say 'time stamps'
  $old = (Get-Date).AddDays(-30); foreach ($f in [IO.Directory]::EnumerateFiles($UE, '*', 'AllDirectories')) { [IO.File]::SetLastWriteTime($f, $old) }
  Remove-Item -Force -ErrorAction SilentlyContinue "$UE\Engine\Build\InstalledBuild.txt"
  Say 'build tool'
  $msbuild = Get-ChildItem "$vs\MSBuild\Current\Bin\MSBuild.exe" | Select-Object -First 1
  Native $msbuild.FullName @("$UE\Engine\Source\Programs\UnrealBuildTool\UnrealBuildTool.csproj", '/t:Build', '/p:Configuration=Development', '/p:Platform=AnyCPU', '/p:TargetFrameworkVersion=v4.6.2', '/verbosity:quiet', '/nologo', '/nodeReuse:false')
  'ready' | Set-Content "$UE\ready.txt"
}
if ((Get-FileHash "$Repo\Tools\ci\win\deps.txt").Hash -ne (Get-FileHash "$Root\manifest\deps.txt" -ErrorAction SilentlyContinue).Hash) {
  Say 'more libraries'
  Native python @("$Repo\Tools\ci\mac\gitdeps.py", "$Root\manifest\Commit.gitdeps.xml", $UE, "$Repo\Tools\ci\win\deps.txt")
  Copy-Item "$Repo\Tools\ci\win\deps.txt" "$Root\manifest\deps.txt"
}
Native python @("$Repo\Tools\ci\win\fix_engine.py", $UE)
Say 'project'
$cfg = "$env:APPDATA\Unreal Engine\UnrealBuildTool"; New-Item -ItemType Directory -Force $cfg | Out-Null
@'
<?xml version="1.0" encoding="utf-8" ?>
<Configuration xmlns="https://www.unrealengine.com/BuildConfiguration">
  <BuildConfiguration><bAllowXGE>false</bAllowXGE><bAllowFASTBuild>false</bAllowFASTBuild><bAllowParallelExecutor>true</bAllowParallelExecutor></BuildConfiguration>
  <WindowsPlatform><Compiler>VisualStudio2022</Compiler><CompilerVersion>14.29.30133</CompilerVersion><WindowsSdkVersion>10.0.19041.0</WindowsSdkVersion></WindowsPlatform>
</Configuration>
'@ | Set-Content "$cfg\BuildConfiguration.xml"
# only files with another content are copied, so the others keep their time
Native python @("$Repo\Tools\ci\win\sync.py", $Repo, $P)

# a failure for a library or a header that was not downloaded: fetch it and go on
function Ubt([string[]]$A, [string]$Log) {
  for ($try = 1; $true; $try++) {
    try { UbtOnce $A $Log; return } catch {
      if ($try -ge 5) { throw }
      python "$Repo\Tools\ci\win\missing.py" "$Repo\Tools\ci\mac\gitdeps.py" "$Root\manifest\Commit.gitdeps.xml" $UE "$Out\$Log" | Out-Host
      if ($LASTEXITCODE -ne 0) { throw }
      Say "again: $Log" | Out-Host
    }
  }
}
function UbtOnce([string[]]$A, [string]$Log) {
  Push-Location "$UE\Engine\Source"
  & "$UE\Engine\Binaries\DotNET\UnrealBuildTool.exe" @A -NoHotReload -NoUBTMakefiles -Progress 2>&1 | Tee-Object -FilePath "$Out\$Log" | Where-Object { $_ -notmatch '^\s*@progress|assuming it is a filename' } | ForEach-Object -Begin { $n = 0; $last = Get-Date } -Process {
    if ($_ -match '^\s*\[(\d+)/(\d+)\]') { if (((Get-Date) - $last).TotalSeconds -gt 120) { $last = Get-Date; "{0:N0} s  {1}" -f ((Get-Date) - $T0).TotalSeconds, $_ } } elseif ($n++ -lt 400) { "$_".Substring(0, [Math]::Min(300, "$_".Length)) } }
  $code = $LASTEXITCODE; Pop-Location; if ($code -ne 0) { throw "UnrealBuildTool: $code" }
}
$Failed = @()
if ($Parts -contains 'worker') { try {
  Say 'shader worker'
  Ubt @('ShaderCompileWorker', 'Win64', 'Development') 'worker.log'
  $W = "$Repo\win-worker"; New-Item -ItemType Directory -Force "$W\Binaries\Win64" | Out-Null
  Copy-Item "$UE\Engine\Binaries\Win64\ShaderCompileWorker*" "$W\Binaries\Win64" -Exclude *.pdb
  foreach ($d in 'ThirdParty\Windows\DirectX\x64') { New-Item -ItemType Directory -Force "$W\Binaries\$d" | Out-Null; Copy-Item "$UE\Engine\Binaries\$d\*.dll" "$W\Binaries\$d" }
  Get-ChildItem "$vs\VC\Redist\MSVC\14.29.30133\x64\Microsoft.VC142.CRT\*.dll" | Copy-Item -Destination "$W\Binaries\Win64"
  Get-ChildItem -Recurse -File $W | Measure-Object Length -Sum | ForEach-Object { "worker: {0} files, {1:N0} MB" -f $_.Count, ($_.Sum / 1MB) }
} catch { "$_"; $Failed += 'worker' } }
if ($Parts -contains 'game') { try {
  Say 'game'
  Ubt @('TheObject', 'Win64', 'Shipping', "-Project=$P\TheObject.uproject") 'game.log'
  Get-ChildItem "$P\Binaries\Win64" | ForEach-Object { "{0,12:N0} {1}" -f $_.Length, $_.Name }
} catch { "$_"; $Failed += 'game' } }
if ($Failed) { Say "failed: $Failed"; exit 1 }
Say 'done'
