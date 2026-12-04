param([string]$ClionHome = '', [ValidateSet('Debug','Release')][string]$Configuration = 'Release', [string]$Proxy = '')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if (-not $ClionHome) {
    $running = Get-Process clion64 -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($running) { $ClionHome = Split-Path (Split-Path $running.Path -Parent) -Parent }
    if (-not $ClionHome -or -not (Test-Path -LiteralPath "$ClionHome/bin/mingw/bin/g++.exe")) {
        $ClionHome = Get-ChildItem -LiteralPath 'C:/Program Files/JetBrains' -Directory | Where-Object { Test-Path -LiteralPath "$($_.FullName)/bin/mingw/bin/g++.exe" } | Sort-Object Name -Descending | Select-Object -First 1 -ExpandProperty FullName
    }
}
if (-not $ClionHome) { throw 'Specify -ClionHome pointing to CLion with its bundled MinGW toolchain.' }
$compilerBin = "$ClionHome/bin/mingw/bin"
$cmake = "$ClionHome/bin/cmake/win/x64/bin/cmake.exe"
$ninja = "$ClionHome/bin/ninja/win/x64/ninja.exe"
foreach ($tool in @($cmake,$ninja,"$compilerBin/g++.exe")) { if (-not (Test-Path -LiteralPath $tool)) { throw "Tool missing: $tool" } }
$oldPath = $env:PATH
$oldProxy = $env:HTTPS_PROXY
try {
    $env:PATH = "$compilerBin;$oldPath"
    if ($Proxy) { $env:HTTPS_PROXY = $Proxy }
    $build = Join-Path $root "build/clion-$($Configuration.ToLowerInvariant())"
    & $cmake -S $root -B $build -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" "-DCMAKE_C_COMPILER=$compilerBin/gcc.exe" "-DCMAKE_CXX_COMPILER=$compilerBin/g++.exe" "-DCMAKE_BUILD_TYPE=$Configuration"
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed' }
    & $cmake --build $build --parallel 6
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
    & "$ClionHome/bin/cmake/win/x64/bin/ctest.exe" --test-dir $build --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
    # CLion bundled GCC uses these runtimes; retain the local compiler's versions with the executable.
    foreach ($dll in @('libstdc++-6.dll','libgcc_s_seh-1.dll','libwinpthread-1.dll')) {
        if (Test-Path -LiteralPath "$compilerBin/$dll") { Copy-Item -LiteralPath "$compilerBin/$dll" -Destination $build -Force }
    }
    Write-Output "Ready: $build/renderer_lab.exe"
} finally { $env:PATH = $oldPath; $env:HTTPS_PROXY = $oldProxy }
