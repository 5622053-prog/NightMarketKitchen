# 用法 powershell -ExecutionPolicy Bypass -File scripts\selftest_food.ps1
# 本文件必须保存为 UTF-8 带 BOM 否则 PowerShell 5.1 会按本地代码页读取中文而报语法错

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$outDir = Join-Path $root 'build\selftest'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw '找不到 vswhere.exe，请确认已安装 Visual Studio 的 C++ 工作负载。'
}

$vsPath = & $vswhere -latest -products * `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
    -property installationPath
if (-not $vsPath) {
    throw 'vswhere 没找到带 C++ 工具链的 Visual Studio。'
}
$vsPath = $vsPath.Trim()

$vcvars = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path -LiteralPath $vcvars)) {
    throw "找不到 vcvars64.bat：$vcvars"
}

$sources = @(
    (Join-Path $root 'Classes\Gameplay\FoodRules.cpp'),
    (Join-Path $root 'Classes\Gameplay\FoodSelfCheck.cpp'),
    (Join-Path $root 'scripts\selftest_food.cpp')
)
foreach ($src in $sources) {
    if (-not (Test-Path -LiteralPath $src)) {
        throw "缺少源文件：$src"
    }
}

$includeDir = Join-Path $root 'Classes'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$clArgs = @('/nologo', '/EHsc', '/utf-8', '/std:c++14', '/W4', "/I`"$includeDir`"")
foreach ($src in $sources) {
    $clArgs += "`"$src`""
}

Push-Location -LiteralPath $outDir
try {
    $cmdLine = "call `"$vcvars`" >nul && cl " + ($clArgs -join ' ') + ' /Fe:selftest_food.exe'
    cmd /c $cmdLine
    if ($LASTEXITCODE -ne 0) {
        throw "编译失败（退出码 $LASTEXITCODE）"
    }

    & (Join-Path $outDir 'selftest_food.exe')
    $runCode = $LASTEXITCODE
}
finally {
    Pop-Location
}

if ($runCode -ne 0) {
    throw "自检未通过（退出码 $runCode）"
}

Write-Host 'selftest_food: OK' -ForegroundColor Green
exit 0
