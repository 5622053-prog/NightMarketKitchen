param([string]$EngineRoot='C:\Dev\cocos2d-x-4.0', [ValidateSet('Debug','Release')][string]$Configuration='Debug')
$ErrorActionPreference='Stop'
$pythonCommand=Get-Command python -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
if (!$pythonCommand) { throw 'Install Python 3 and enable Add python.exe to PATH, then reopen the terminal.' }
$pythonExe=$pythonCommand.Source
& $pythonExe -c 'import sys; sys.exit(0 if sys.version_info.major == 3 else 1)'
if ($LASTEXITCODE -ne 0) { throw 'python must run Python 3. Check python --version.' }
$projectRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
if (!(Test-Path -LiteralPath (Join-Path $projectRoot 'CMakeLists.txt'))) { throw 'Run the copy in the repository scripts directory after project initialization.' }
if (!(Test-Path -LiteralPath (Join-Path $EngineRoot 'cocos\CMakeLists.txt'))) { throw "SDK not found: $EngineRoot" }
$locator=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (!(Test-Path -LiteralPath $locator)) { throw 'Install Visual Studio Desktop development with C++ first.' }
$vs=(& $locator -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
if (!$vs) { throw 'Visual Studio C++ compiler not found.' }
$cmake=Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$ninja=Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe'
$dev=Join-Path $vs 'Common7\Tools\VsDevCmd.bat'
if (!(Test-Path -LiteralPath $cmake) -or !(Test-Path -LiteralPath $ninja)) { throw 'Install the Visual Studio C++ CMake tools component.' }
$build=Join-Path $projectRoot ('build\'+$Configuration)
New-Item -ItemType Directory -Force -Path $build | Out-Null
$engineCmake=[IO.Path]::GetFullPath($EngineRoot).Replace('\','/')
$pythonCmake=$pythonExe.Replace('\','/')
# === [本步新增：编译器升级后重新配置] begin ===
$freshOption = ''
$cache = Join-Path $build 'CMakeCache.txt'
if (Test-Path -LiteralPath $cache) {
    $compilerEntry = Select-String -LiteralPath $cache -Pattern '^CMAKE_CXX_COMPILER:FILEPATH=(.+)$' |
        Select-Object -First 1
    if ($compilerEntry) {
        $cachedCompiler = $compilerEntry.Matches[0].Groups[1].Value
        if ([IO.Path]::IsPathRooted($cachedCompiler) -and
            -not (Test-Path -LiteralPath $cachedCompiler -PathType Leaf)) {
            Write-Host "CMake cached compiler is missing, configuring $Configuration again."
            $freshOption = ' --fresh'
        }
    }
}
# === [本步新增：编译器升级后重新配置] end ===
$runner=Join-Path $build 'build-local.cmd'
$lines=@('@echo off','set VSLANG=1033',('call "{0}" -arch=x86 -host_arch=x64 >nul' -f $dev),'if errorlevel 1 exit /b %errorlevel%',('"{0}"{7} -S "{1}" -B "{2}" -G Ninja "-DCMAKE_MAKE_PROGRAM={3}" "-DCOCOS2DX_ROOT_PATH={4}" "-DPYTHON_COMMAND={6}" -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_BUILD_TYPE={5} -DBUILD_EDITOR_COCOSTUDIO=OFF -DBUILD_EXTENSIONS=OFF' -f $cmake,$projectRoot,$build,$ninja,$engineCmake,$Configuration,$pythonCmake,$freshOption),'if errorlevel 1 exit /b %errorlevel%',('"{0}" --build "{1}" --parallel 4' -f $cmake,$build),'exit /b %errorlevel%')
[IO.File]::WriteAllLines($runner,$lines,[Text.Encoding]::Default)
& $env:ComSpec /d /c $runner
if ($LASTEXITCODE -ne 0) { throw 'Build failed. Read the first error above; do not launch an old executable.' }
Write-Host "BUILD_OK: $build\bin\NightMarketKitchen\NightMarketKitchen.exe"
