param(
    [string]$RepoRoot = ''
)

# 用法 powershell -ExecutionPolicy Bypass -File scripts\selftest_stage6.ps1
# 不传 RepoRoot 时使用脚本所在仓库
$ErrorActionPreference = 'Stop'

$repoRootFromScript = Split-Path -Parent $PSScriptRoot
if (-not $RepoRoot) {
    $RepoRoot = $repoRootFromScript
}
$outDir = Join-Path $repoRootFromScript 'build\selftest_stage6'
$classes = Join-Path $RepoRoot 'Classes'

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
    (Join-Path $classes 'Gameplay\FoodRules.cpp'),
    (Join-Path $classes 'Gameplay\FryingPan.cpp'),
    (Join-Path $classes 'Gameplay\DishRules.cpp'),
    (Join-Path $classes 'Gameplay\FriedEggDish.cpp'),
    (Join-Path $classes 'Plates\PlateSystem.cpp'),
    (Join-Path $classes 'Gameplay\PlatingStation.cpp'),
    (Join-Path $classes 'Gameplay\Stage6SelfCheck.cpp'),
    (Join-Path $PSScriptRoot 'selftest_stage6.cpp')
)
foreach ($src in $sources) {
    if (-not (Test-Path -LiteralPath $src)) {
        throw "缺少源文件 $src"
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
    $cmdLine += ' /Fe:selftest_stage6.exe'
    cmd /c $cmdLine
    if ($LASTEXITCODE -ne 0) {
        throw "编译失败 退出码 $LASTEXITCODE"
    }

    & (Join-Path $outDir 'selftest_stage6.exe')
    $runCode = $LASTEXITCODE
}
finally {
    Pop-Location
}

if ($runCode -ne 0) {
    throw "selftest_stage6 失败 退出码 $runCode"
}
Write-Host 'selftest_stage6: OK'
