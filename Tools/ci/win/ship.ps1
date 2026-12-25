# ship.ps1 TAG : packs the folder of the game and puts it into the releases of the private repository
param([string]$Tag)
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$Repo = (Get-Location).Path; $F = "D:\game\TheObject-$Tag-Windows.zip"; Remove-Item -Force $F -ErrorAction SilentlyContinue
Push-Location 'D:\game'; & 7z a -tzip -mx=5 -mcu=on $F 'The Object' | Select-Object -Last 4; if ($LASTEXITCODE -ne 0) { throw '7z' }; Pop-Location
$s = (Get-Item $F).Length; "{0:N0} bytes  sha256 {1}" -f $s, (Get-FileHash $F).Hash
if ($s -ge 2100000000) { throw 'larger than a release file may be' }
gh release view $Tag -R $env:GITHUB_REPOSITORY *> $null
if ($LASTEXITCODE -ne 0) { gh release create $Tag -R $env:GITHUB_REPOSITORY --target $env:GITHUB_SHA --prerelease --title "The Object $Tag" --notes-file "$Repo\Tools\ci\release_notes.md" }
gh release upload $Tag $F -R $env:GITHUB_REPOSITORY --clobber; if ($LASTEXITCODE -ne 0) { throw 'upload' }
gh release view $Tag -R $env:GITHUB_REPOSITORY --json 'url,assets' --jq '.url, (.assets[]|"\(.name) \(.size)")'
