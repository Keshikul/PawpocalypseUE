# Builds pawsim.exe, the economy forecaster (D48, docs/ECONOMY-TOOL-PLAN-2026-12-16.md), with plain MSVC: PawCore's rule
# sources (Private/*.cpp but the Unreal module glue) plus the runner (Tests/PcSimRun.cpp) and the CLI (Tests/PawSimMain.cpp),
# under /DPAWSIM_TOOL (UBT compiles those two files empty). No engine, no window, no save, no Steam.
#
#   powershell -ExecutionPolicy Bypass -File tools\build_pawsim.ps1                 # build -> ..\build\pawsim\pawsim.exe
#   ..\build\pawsim\pawsim.exe --data Data --seed 1 --out ..\build\econ\pawsim\soakbot_seed1.log
param()
$ErrorActionPreference = 'Stop'

$Root = Split-Path -Parent $PSScriptRoot
$Core = Join-Path $Root 'Source\PawCore'
$Out = Join-Path (Split-Path -Parent $Root) 'build\pawsim'
$Obj = Join-Path $Out 'obj'
New-Item -ItemType Directory -Force $Obj | Out-Null

$VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $VsWhere)) { throw "vswhere.exe not found: install Visual Studio 2022 with the C++ workload (KB U/01 §2)." }
$VsPath = & $VsWhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $VsPath) { throw 'No Visual Studio with the x64 C++ tools found.' }
$VcVars = Join-Path $VsPath 'VC\Auxiliary\Build\vcvars64.bat'

$Sources = @(Get-ChildItem (Join-Path $Core 'Private') -Filter *.cpp -Recurse | Where-Object { $_.Name -ne 'PawCoreModule.cpp' })
$Sources += Get-Item (Join-Path $Core 'Tests\PcSimRun.cpp')
$Sources += Get-Item (Join-Path $Core 'Tests\PawSimMain.cpp')
# In a response file: cmd /c refuses a command line over 8191 characters (build_pawcore_tests.ps1).
$Rsp = Join-Path $Out 'sources.rsp'
($Sources | ForEach-Object { '"' + $_.FullName + '"' }) -join "`r`n" | Set-Content -Path $Rsp -Encoding ascii
$SourceArgs = '@"' + $Rsp + '"'

# The PawCore tests' flags (C++17, /W4 /WX) so a warning the engine build would reject fails here first.
$Exe = Join-Path $Out 'pawsim.exe'
$Cl = "cl /nologo /MP /std:c++17 /EHsc /W4 /WX /permissive- /utf-8 /O2 /DPAWSIM_TOOL=1 /D_CRT_SECURE_NO_WARNINGS " +
	"/I`"$Core\Public`" /I`"$Core\Private`" /Fo`"$Obj\\`" /Fe`"$Exe`" $SourceArgs"

$Log = Join-Path $Out 'build.log'
# Redirect inside cmd: vcvars64 writes a harmless "vswhere.exe is not recognized" to stderr (see build_pawcore_tests.ps1).
cmd /c "`"$VcVars`" >nul 2>&1 && $Cl > `"$Log`" 2>&1"
if ($LASTEXITCODE -ne 0) {
	Get-Content $Log
	Write-Host "pawsim build FAILED (log: $Log)"
	exit 1
}
Write-Host "Built $Exe from $($Sources.Count) source files"
exit 0
