param([ValidateSet('Debug','Release')][string]$Configuration='Debug')
$ErrorActionPreference='Stop'
$projectRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$folder=Join-Path $projectRoot ('build\'+$Configuration+'\bin\NightMarketKitchen')
$exe=Join-Path $folder 'NightMarketKitchen.exe'
if (!(Test-Path -LiteralPath $exe)) { throw 'Executable not found. Run scripts/build.ps1 first.' }
Start-Process -FilePath $exe -WorkingDirectory $folder
