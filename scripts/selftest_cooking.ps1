param(
    [string]$RepoRoot = ''
)

# 任务单要求的独立自检入口 实际编译和用例由 selftest_fried_egg.ps1 完成
$ErrorActionPreference = 'Stop'

$inner = Join-Path $PSScriptRoot 'selftest_fried_egg.ps1'
if (-not (Test-Path -LiteralPath $inner)) {
    throw "缺少自检脚本 $inner"
}

& $inner -RepoRoot $RepoRoot
exit $LASTEXITCODE
