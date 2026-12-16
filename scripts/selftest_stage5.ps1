param(
    [string]$RepoRoot = ''
)

# Usage: powershell -ExecutionPolicy Bypass -File scripts\selftest_stage5.ps1
$ErrorActionPreference = 'Stop'

$repoRootFromScript = Split-Path -Parent $PSScriptRoot
if (-not $RepoRoot) {
    $RepoRoot = $repoRootFromScript
}
$outDir = Join-Path $repoRootFromScript 'build\selftest_stage5'
$classes = Join-Path $RepoRoot 'Classes'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw 'vswhere.exe not found; install the Visual Studio C++ workload'
}

$vsPath = & $vswhere -latest -products * `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
    -property installationPath
if (-not $vsPath) {
    throw 'No Visual Studio installation with the C++ toolchain was found'
}
$vsPath = $vsPath.Trim()

$vcvars = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path -LiteralPath $vcvars)) {
    throw "vcvars64.bat not found: $vcvars"
}

$sources = @(
    (Join-Path $classes 'Gameplay\FoodRules.cpp'),
    (Join-Path $classes 'Gameplay\FoodSelfCheck.cpp'),
    (Join-Path $classes 'Gameplay\EggCrate.cpp'),
    (Join-Path $classes 'Gameplay\EmptyTable.cpp'),
    (Join-Path $classes 'Gameplay\PickupSelfCheck.cpp'),
    (Join-Path $classes 'Plates\PlateSystem.cpp'),
    (Join-Path $classes 'Gameplay\FryingPan.cpp'),
    (Join-Path $classes 'Gameplay\TrashBin.cpp'),
    (Join-Path $classes 'Gameplay\FriedEggDish.cpp'),
    (Join-Path $classes 'Gameplay\PlatingStation.cpp'),
    (Join-Path $classes 'Gameplay\FriedEggSelfCheck.cpp'),
    (Join-Path $classes 'Gameplay\RiceBin.cpp'),
    (Join-Path $classes 'Gameplay\BeefBox.cpp'),
    (Join-Path $classes 'Gameplay\CuttingBoard.cpp'),
    (Join-Path $classes 'Gameplay\DishRules.cpp'),
    (Join-Path $classes 'Gameplay\Stage4SelfCheck.cpp'),
    (Join-Path $classes 'Gameplay\PepperBox.cpp'),
    (Join-Path $classes 'Gameplay\MushroomBox.cpp'),
    (Join-Path $classes 'Gameplay\GrillStation.cpp'),
    (Join-Path $classes 'Gameplay\Stage5SelfCheck.cpp'),
    (Join-Path $PSScriptRoot 'selftest_stage5.cpp')
)
foreach ($src in $sources) {
    if (-not (Test-Path -LiteralPath $src)) {
        throw "Missing source file: $src"
    }
}

New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$clArgs = @('/nologo', '/EHsc', '/utf-8', '/std:c++14', '/W4')
$clArgs += "/I`"$classes`""
foreach ($src in $sources) {
    $clArgs += "`"$src`""
}

Push-Location -LiteralPath $outDir
try {
    $cmdLine = "call `"$vcvars`" >nul && cl " + ($clArgs -join ' ')
    $cmdLine += ' /Fe:selftest_stage5.exe'
    cmd /c $cmdLine
    if ($LASTEXITCODE -ne 0) {
        throw "Compilation failed with exit code $LASTEXITCODE"
    }

    & (Join-Path $outDir 'selftest_stage5.exe')
    $runCode = $LASTEXITCODE
}
finally {
    Pop-Location
}

if ($runCode -ne 0) {
    throw "Self-check failed with exit code $runCode"
}

Write-Host 'selftest_stage5: OK' -ForegroundColor Green
exit 0
