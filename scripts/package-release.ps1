param(
    [string]$EngineRoot = 'C:\Dev\cocos2d-x-4.0',
    [string]$OutputDirectory,
    [ValidatePattern('^[A-Za-z0-9][A-Za-z0-9._-]*$')]
    [string]$PackageName = 'NightMarketKitchen-Stage8'
)
$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
if (-not $OutputDirectory) { $OutputDirectory = Join-Path $repo 'build/dist' }
$target = Join-Path $OutputDirectory $PackageName
$archive = Join-Path $OutputDirectory ($PackageName + '.zip')
if ((Test-Path -LiteralPath $target) -or (Test-Path -LiteralPath $archive)) {
    throw 'This package name already exists. Use -PackageName to keep builds separate.'
}

$bin = Join-Path $repo 'build/Release/bin/NightMarketKitchen'
$exe = Join-Path $bin 'NightMarketKitchen.exe'
$models = Join-Path $bin 'Resources/stall'
$sourceHomeFade = Join-Path $repo 'Resources/home_fade.png'
$builtHomeFade = Join-Path $bin 'Resources/home_fade.png'
$licenses = Join-Path $EngineRoot 'licenses'
foreach ($requiredPath in @($exe, $models, $sourceHomeFade, $builtHomeFade, $licenses)) {
    if (-not (Test-Path -LiteralPath $requiredPath)) {
        throw "Missing $requiredPath. Build Release and verify the Cocos2d-x installation."
    }
}
$version = (git -C $repo rev-parse --short HEAD)
if ($LASTEXITCODE -ne 0 -or -not $version) { throw 'Build and package from a Git checkout.' }

# Bundle the x86 runtime from the same Visual Studio installation used for building.
$locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
if (-not (Test-Path -LiteralPath $locator)) { throw 'Cannot locate the Visual Studio C++ installation.' }
$vs = (& $locator -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
if (-not $vs) { throw 'Visual Studio C++ tools were not found.' }
$redistRoot = Join-Path $vs 'VC/Redist/MSVC'
$runtimeFolder = Get-ChildItem -LiteralPath $redistRoot -Directory |
    Where-Object { $_.Name -match '^\d+\.\d+\.\d+$' } |
    Sort-Object { [version]$_.Name } -Descending |
    ForEach-Object {
        $x86 = Join-Path $_.FullName 'x86'
        if (Test-Path -LiteralPath $x86) {
            Get-ChildItem -LiteralPath $x86 -Directory -Filter 'Microsoft.VC*.CRT'
        }
    } | Select-Object -First 1
if (-not $runtimeFolder) { throw 'The Visual Studio x86 C++ runtime files were not found.' }

$resourceTarget = Join-Path $target 'Resources'
New-Item -ItemType Directory -Force -Path $resourceTarget | Out-Null
Copy-Item -LiteralPath $exe -Destination $target
Get-ChildItem -LiteralPath $bin -File -Filter '*.dll' | Copy-Item -Destination $target
Get-ChildItem -LiteralPath $runtimeFolder.FullName -File -Filter '*.dll' | Copy-Item -Destination $target
Copy-Item -LiteralPath $models -Destination $resourceTarget -Recurse
Copy-Item -LiteralPath $builtHomeFade -Destination $resourceTarget
Copy-Item -LiteralPath $licenses -Destination (Join-Path $target 'licenses') -Recurse
Copy-Item -LiteralPath (Join-Path $repo 'docs/THIRD_PARTY.txt') -Destination (Join-Path $target 'licenses')
Copy-Item -LiteralPath (Join-Path $repo 'README.md') -Destination $target

$hash = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
@(
    "Night Market Kitchen | Windows x86 Release"
    "Source commit: $version"
    "EXE SHA256: $hash"
    'Open NightMarketKitchen.exe after extracting the entire directory. See README.md for controls.'
) | Set-Content -Encoding UTF8 -LiteralPath (Join-Path $target 'VERSION.txt')
Compress-Archive -LiteralPath $target -DestinationPath $archive
Write-Host "PACKAGE_OK: $archive"

# Verify the archive itself, including the home page gradient that is not under stall/.
$verify = Join-Path $OutputDirectory ($PackageName + '-verify-' + [guid]::NewGuid().ToString('N'))
Expand-Archive -Path $archive -DestinationPath $verify
$extracted = Join-Path $verify $PackageName
foreach ($requiredPath in @(
    (Join-Path $extracted 'NightMarketKitchen.exe'),
    (Join-Path $extracted 'Resources/home_fade.png'),
    (Join-Path $extracted 'Resources/stall'),
    (Join-Path $extracted 'README.md'),
    (Join-Path $extracted 'VERSION.txt'),
    (Join-Path $extracted 'licenses')
)) {
    if (-not (Test-Path -LiteralPath $requiredPath)) {
        throw "Extracted package is missing $requiredPath"
    }
}
Write-Host "PACKAGE_VERIFY_OK: $archive"
$base = (Resolve-Path -LiteralPath $OutputDirectory).Path
$verified = (Resolve-Path -LiteralPath $verify).Path
if ((Split-Path -Parent $verified) -eq $base -and (Split-Path -Leaf $verified) -like "$PackageName-verify-*") {
    Remove-Item -LiteralPath $verified -Recurse -Force
}
