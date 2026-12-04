param(
    [string]$CoreLibraryPath = $env:ASYNC_HTTPS_CORE_PATH,
    [string]$ArduinoJsonSrcPath = $env:ARDUINOJSON_743_SRC
)
$ErrorActionPreference = 'Stop'
$testRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = (Resolve-Path (Join-Path $testRoot '..')).Path
if (-not $CoreLibraryPath) { $CoreLibraryPath = Join-Path (Split-Path -Parent $repoRoot) 'AsyncHttpsServer' }
$CoreLibraryPath = (Resolve-Path -LiteralPath $CoreLibraryPath).Path
if (-not $ArduinoJsonSrcPath) { throw 'Pass -ArduinoJsonSrcPath pointing to ArduinoJson 7.4.3/src or set ARDUINOJSON_743_SRC.' }
$ArduinoJsonSrcPath = (Resolve-Path -LiteralPath $ArduinoJsonSrcPath).Path
$coreSource = Join-Path $CoreLibraryPath 'src'
$python = if ($env:PYTHON) { $env:PYTHON } else { 'python' }
& $python (Join-Path $testRoot 'check_dependency_version.py') $ArduinoJsonSrcPath
if ($LASTEXITCODE -ne 0) { throw 'ArduinoJson dependency version check failed.' }
$adapterSource = Join-Path $repoRoot 'src'
$properties = Join-Path (Split-Path -Parent $ArduinoJsonSrcPath) 'library.properties'
if (-not (Test-Path -LiteralPath $properties -PathType Leaf)) { throw "ArduinoJson library.properties missing: $properties" }
$versionLine = Get-Content -LiteralPath $properties | Where-Object { $_ -match '^version=' } | Select-Object -First 1
if ($versionLine -ne 'version=7.4.3') { throw "Only ArduinoJson 7.4.3 is qualified here; found '$versionLine'." }
$compilerName = if ($env:CXX) { $env:CXX } else { 'g++' }
$compiler = Get-Command $compilerName -ErrorAction SilentlyContinue
if (-not $compiler) { throw "Host compiler '$compilerName' is not on PATH." }
$buildRoot = Join-Path $env:TEMP 'asynchttps-json-adapter-host-tests'
New-Item -ItemType Directory -Force -Path $buildRoot | Out-Null
$exe = Join-Path $buildRoot 'test_json_adapter.exe'
$flags = @(); if ($env:CXXFLAGS) { $flags = @($env:CXXFLAGS -split '\s+' | Where-Object { $_ }) }
& $compiler.Source @flags -std=c++17 -Wall -Wextra -Werror -pthread -DASYNC_HTTPS_TEST_HOOKS `
    -I (Join-Path $testRoot 'host_stubs') -I $coreSource -I $adapterSource -I $ArduinoJsonSrcPath `
    (Join-Path $testRoot 'test_json_adapter.cpp') `
    (Join-Path $testRoot 'host_stubs\stub_runtime.cpp') `
    (Join-Path $coreSource 'ResponseWriter.cpp') (Join-Path $coreSource 'RequestView.cpp') -o $exe
if ($LASTEXITCODE -ne 0) { throw "Adapter host compilation failed ($LASTEXITCODE)." }
& $exe
if ($LASTEXITCODE -ne 0) { throw "Adapter host regression failed ($LASTEXITCODE)." }
$profileSources = @(
    (Join-Path $repoRoot 'extras/tests/profiles/JsonCoreFirst.cpp'),
    (Join-Path $repoRoot 'extras/tests/profiles/JsonCoreLast.cpp'),
    (Join-Path $repoRoot 'extras/tests/profiles/JsonAdapterSurface.cpp'),
    (Join-Path $repoRoot 'extras/tests/profiles/ArduinoJsonCustomCompatibility/JsonCustomCoreFirst.cpp'),
    (Join-Path $repoRoot 'extras/tests/profiles/ArduinoJsonCustomCompatibility/JsonCustomCoreLast.cpp'),
    (Join-Path $repoRoot 'extras/tests/profiles/ArduinoJsonCustomCompatibility/JsonAdapterSurface.cpp')
)
foreach ($profile in $profileSources) {
    $object = Join-Path $buildRoot (([IO.Path]::GetFileNameWithoutExtension($profile)) + '.o')
    $includePaths = @('-I', (Join-Path $testRoot 'host_stubs'), '-I', $coreSource, '-I', $adapterSource, '-I', $ArduinoJsonSrcPath, '-I', (Split-Path -Parent $profile))
    & $compiler.Source @flags -std=c++17 -Wall -Wextra -Werror -DASYNC_HTTPS_TEST_HOOKS @includePaths -c $profile -o $object
    if ($LASTEXITCODE -ne 0) { throw "Adapter profile compilation failed: $profile" }
}
Write-Output 'ArduinoJson Core-first/Core-last and adapter surface profiles: PASS'
