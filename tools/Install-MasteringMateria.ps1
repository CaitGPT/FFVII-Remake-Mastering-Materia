param(
    [ValidateSet('Install', 'Uninstall', 'Status')] [string]$Mode = 'Status',
    [Parameter(Mandatory = $true)] [string]$Game,
    [string]$NativeDll,
    [switch]$Dev
)
# Installs Mastering Materia for Remake (C++) into FINAL FANTASY VII REMAKE INTERGRADE's UE4SS 4.0.0 Mods folder,
# End\Binaries\Win64\ue4ss\Mods\MasteringMateria, enabled by an empty enabled.txt in that folder. mods.txt is not touched.
#   -Mode Install   copies the DLL and writes enabled.txt
#   -Mode Uninstall removes the folder
#   -Mode Status    shows what is installed and the hash
#   -Dev            also writes dev.txt: enables the TEST-ONLY preset.txt and full.txt. Never for a release.
# The game must be closed for Install/Uninstall.
$ErrorActionPreference = 'Stop'
# Not a parameter default: $PSScriptRoot is empty there under powershell -File (Windows PowerShell 5.1)
if (-not $NativeDll) { $NativeDll = Join-Path (Split-Path $PSScriptRoot -Parent) 'build\native\Release\main.dll' }
$mods = Join-Path $Game 'End\Binaries\Win64\ue4ss\Mods'
$cpp = Join-Path $mods 'MasteringMateria'

if ($Mode -ne 'Status' -and (Get-Process ff7remake_ -ErrorAction SilentlyContinue)) { throw 'Close the game first.' }
if (-not (Test-Path -LiteralPath $mods)) { throw "No UE4SS Mods folder at ${mods}: install UE4SS 4.0.0 first." }

switch ($Mode) {
    'Install' {
        if (-not (Test-Path -LiteralPath $NativeDll)) { throw "Build the native helper first: $NativeDll" }
        New-Item -ItemType Directory -Force (Join-Path $cpp 'dlls') | Out-Null
        Copy-Item -LiteralPath $NativeDll (Join-Path $cpp 'dlls\main.dll') -Force
        [System.IO.File]::WriteAllText((Join-Path $cpp 'enabled.txt'), '')
        $devFile = Join-Path $cpp 'dev.txt'
        if ($Dev) { [System.IO.File]::WriteAllText($devFile, "dev`r`n") } elseif (Test-Path $devFile) { Remove-Item $devFile }
        "installed to $cpp (dev: $([bool]$Dev))"
    }
    'Uninstall' {
        if (Test-Path -LiteralPath $cpp) { Remove-Item -LiteralPath $cpp -Recurse -Force }
        'uninstalled'
    }
    'Status' {
        $dll = Join-Path $cpp 'dlls\main.dll'
        if (Test-Path -LiteralPath $dll) { Get-FileHash -Algorithm SHA256 -LiteralPath $dll | Format-List Hash, Path } else { 'not installed' }
        if (Test-Path -LiteralPath (Join-Path $cpp 'enabled.txt')) { 'enabled.txt present' }
        if (Test-Path -LiteralPath (Join-Path $cpp 'dev.txt')) { 'dev.txt present: TEST-ONLY preset enabled' }
    }
}
