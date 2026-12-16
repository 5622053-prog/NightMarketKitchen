param(
    [string]$RepoRoot = ''
)

# 用法 powershell -ExecutionPolicy Bypass -File scripts\selftest_fried_egg.ps1
# 不传 RepoRoot 时优先使用脚本所在仓库 找不到基础源码再回退到本机路径
$ErrorActionPreference = 'Stop'

$packageRoot = Split-Path -Parent $PSScriptRoot
if (-not $RepoRoot) {
    if (Test-Path -LiteralPath (Join-Path $packageRoot 'Classes\Gameplay\FoodRules.cpp')) {
        $RepoRoot = $packageRoot
    }
    else {
        $RepoRoot = 'C:\Dev\NightMarketKitchen'
    }
}
$outDir = Join-Path $packageRoot 'build\selftest_fried_egg'
$repoClasses = Join-Path $RepoRoot 'Classes'
$packageClasses = Join-Path $packageRoot 'Classes'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw '找不到 vswhere.exe 请确认已安装 Visual Studio 的 C++ 工作负载'
}

$vsPath = & $vswhere -latest -products * `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
    -property installationPath
if (-not $vsPath) {
    throw 'vswhere 没找到带 C++ 工具链的 Visual Studio'
}
$vsPath = $vsPath.Trim()

$vcvars = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path -LiteralPath $vcvars)) {
    throw "找不到 vcvars64.bat $vcvars"
}

$sources = @(
    (Join-Path $repoClasses 'Gameplay\FoodRules.cpp'),
    (Join-Path $repoClasses 'Gameplay\FoodSelfCheck.cpp'),
    (Join-Path $repoClasses 'Gameplay\EggCrate.cpp'),
    (Join-Path $repoClasses 'Gameplay\EmptyTable.cpp'),
    (Join-Path $repoClasses 'Gameplay\PickupSelfCheck.cpp'),
    (Join-Path $repoClasses 'Plates\PlateSystem.cpp'),
    (Join-Path $packageClasses 'Gameplay\FryingPan.cpp'),
    (Join-Path $packageClasses 'Gameplay\GrillStation.cpp'),
    (Join-Path $packageClasses 'Gameplay\TrashBin.cpp'),
    (Join-Path $packageClasses 'Gameplay\FriedEggDish.cpp'),
    (Join-Path $packageClasses 'Gameplay\DishRules.cpp'),
    (Join-Path $packageClasses 'Gameplay\PlatingStation.cpp'),
    (Join-Path $packageClasses 'Gameplay\FriedEggSelfCheck.cpp'),
    (Join-Path $PSScriptRoot 'selftest_fried_egg.cpp')
)
foreach ($src in $sources) {
    if (-not (Test-Path -LiteralPath $src)) {
        throw "缺少源文件 $src"
    }
}

New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$clArgs = @('/nologo', '/EHsc', '/utf-8', '/std:c++14', '/W4')
$clArgs += "/I`"$packageClasses`""
$clArgs += "/I`"$repoClasses`""
foreach ($src in $sources) {
    $clArgs += "`"$src`""
}

Push-Location -LiteralPath $outDir
try {
    $cmdLine = "call `"$vcvars`" >nul && cl " + ($clArgs -join ' ')
    $cmdLine += ' /Fe:selftest_fried_egg.exe'
    cmd /c $cmdLine
    if ($LASTEXITCODE -ne 0) {
        throw "编译失败 退出码 $LASTEXITCODE"
    }

    & (Join-Path $outDir 'selftest_fried_egg.exe')
    $runCode = $LASTEXITCODE
}
finally {
    Pop-Location
}

if ($runCode -ne 0) {
    throw "自检未通过 退出码 $runCode"
}

Write-Host 'selftest_fried_egg: OK' -ForegroundColor Green
exit 0
