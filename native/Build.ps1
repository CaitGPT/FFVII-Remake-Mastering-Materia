param(
    [string]$BuildDirectory = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build\native')
)
# Builds Mastering Materia for Remake against UE4SS 4.0.0 (30afe5f) and an import library made from the UE4SS.dll it runs with.
# The machine's paths come from tools\build-config.local.json (not in git):
#   cmake        CMake that can drive Visual Studio 2022's C++ build tools
#   python       a Python with pefile
#   ue4ssSource  RE-UE4SS at tag v4.0.0, with its submodules
#   ue4ssDll     UE4SS.dll of the official 4.0.0 release
#   headerDeps   a folder with zydis-v4.1.0\, imgui\ and ImGuiColorTextEdit\ (headers only)
# {fmt} is not needed: native\shim\fmt stands in for it. The output is build\native\Release\main.dll.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$configPath = Join-Path $root 'tools\build-config.local.json'
if (-not (Test-Path -LiteralPath $configPath)) { throw "Missing $configPath; see the comments at the top of this script." }
$config = Get-Content -LiteralPath $configPath -Raw | ConvertFrom-Json
$commit = & git -C $config.ue4ssSource rev-parse HEAD
if ($commit -ne '30afe5fff94a94c2313e220b2002059a080da9a0') { throw "ue4ssSource is not v4.0.0: $commit" }
New-Item -ItemType Directory -Force $BuildDirectory | Out-Null
$def = Join-Path $BuildDirectory 'UE4SS.def'
& $config.python (Join-Path $root 'tools\make_import_lib.py') $config.ue4ssDll $def
if ($LASTEXITCODE -ne 0) { throw 'Could not read the exports of UE4SS.dll.' }
& $config.cmake -S $PSScriptRoot -B $BuildDirectory -G 'Visual Studio 17 2022' -A x64 `
    "-DUE4SS_SOURCE=$($config.ue4ssSource)" "-DHEADER_DEPS=$($config.headerDeps)" "-DUE4SS_DEF=$def"
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed with exit code $LASTEXITCODE" }
& $config.cmake --build $BuildDirectory --config Release -- /m /nodeReuse:false
if ($LASTEXITCODE -ne 0) { throw "CMake build failed with exit code $LASTEXITCODE" }
$dll = Join-Path $BuildDirectory 'Release\main.dll'
& $config.python (Join-Path $root 'tools\make_import_lib.py') --check $config.ue4ssDll $dll
if ($LASTEXITCODE -ne 0) { throw 'main.dll needs something UE4SS.dll does not export.' }
Get-FileHash -Algorithm SHA256 -LiteralPath $dll
