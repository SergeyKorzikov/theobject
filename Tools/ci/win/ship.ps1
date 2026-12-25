# ship.ps1 TAG : packs the folder of the game; the owner publishes it, see publish.yml
param([string]$Tag)
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$Repo = (Get-Location).Path; New-Item -ItemType Directory -Force "$Repo\ship-win" | Out-Null; $F = "$Repo\ship-win\TheObject-$Tag-Windows.zip"; Remove-Item -Force $F -ErrorAction SilentlyContinue
Push-Location 'D:\game'; & 7z a -tzip -mx=5 -mcu=on $F 'The Object' | Select-Object -Last 4; if ($LASTEXITCODE -ne 0) { throw '7z' }; Pop-Location
"{0:N0} bytes  sha256 {1}" -f (Get-Item $F).Length, (Get-FileHash $F).Hash
