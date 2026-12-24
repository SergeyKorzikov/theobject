$ErrorActionPreference = 'Continue'
"cores $env:NUMBER_OF_PROCESSORS"; Get-CimInstance Win32_ComputerSystem | ForEach-Object { "memory {0:N1} GB" -f ($_.TotalPhysicalMemory / 1GB) }
Get-CimInstance Win32_Processor | ForEach-Object { $_.Name }
Get-PSDrive -PSProvider FileSystem | ForEach-Object { "{0}: free {1:N1} GB used {2:N1} GB" -f $_.Name, ($_.Free / 1GB), ($_.Used / 1GB) }
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -all -products * -format json | ConvertFrom-Json
foreach ($v in $vs) { "$($v.displayName) $($v.installationVersion) $($v.installationPath)"; Get-ChildItem "$($v.installationPath)\VC\Tools\MSVC" -ErrorAction SilentlyContinue | ForEach-Object { "  toolset $($_.Name)" }; Get-ChildItem "$($v.installationPath)\VC\Redist\MSVC" -ErrorAction SilentlyContinue | ForEach-Object { "  redist $($_.Name)" } }
"SDK:"; Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\Include" | ForEach-Object { "  $($_.Name)" }
"targeting packs:"; Get-ChildItem "${env:ProgramFiles(x86)}\Reference Assemblies\Microsoft\Framework\.NETFramework" -Directory | ForEach-Object { "  $($_.Name)" }
Get-ChildItem 'HKLM:\SOFTWARE\Microsoft\NET Framework Setup\NDP\v4\Full' -ErrorAction SilentlyContinue; (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\NET Framework Setup\NDP\v4\Full').Version
foreach ($t in 'ninja', 'python', 'zstd', 'tar', '7z', 'cmake', 'git', 'gh', 'clang-cl', 'msbuild') { $c = Get-Command $t -ErrorAction SilentlyContinue; "$t -> $($c.Source)" }
foreach ($d in 'd3d10warp.dll', 'd3d11.dll', 'dxgi.dll', 'D3DCompiler_47.dll', 'XAudio2_9.dll', 'XINPUT1_3.dll', 'xinput1_4.dll', 'vulkan-1.dll', 'X3DAudio1_7.dll') { "$d $(Test-Path "$env:SystemRoot\System32\$d")" }
Get-CimInstance Win32_VideoController | ForEach-Object { "video $($_.Name) $($_.DriverVersion)" }
Get-CimInstance Win32_SoundDevice | ForEach-Object { "sound $($_.Name)" }
"defender:"; (Get-MpPreference -ErrorAction SilentlyContinue).DisableRealtimeMonitoring; (Get-MpPreference -ErrorAction SilentlyContinue).ExclusionPath
exit 0
