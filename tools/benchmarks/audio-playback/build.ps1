#Requires -Version 7.0
# Reuse the Release engine built by WindowsDesktop/run-tests.ps1.
param(
    [Parameter(Mandatory)]
    [string]$OutDir
)

$ErrorActionPreference = 'Stop'
if (-not $IsWindows) { throw 'This benchmark requires Windows and MSVC x64 tools.' }
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../../..')).Path
$lib = Join-Path $repo 'Siv3D/lib/Windows'
if (-not (Test-Path -LiteralPath "$lib/siv3d/Siv3D.lib" -PathType Leaf)) {
    throw 'Build the current Release engine with ./WindowsDesktop/run-tests.ps1 first.'
}
$out = (New-Item -ItemType Directory -Force -Path $OutDir).FullName

$vswhere = "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
$vs = & $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if ($LASTEXITCODE -ne 0 -or -not $vs) { throw 'MSVC x64 tools were not found.' }
Import-Module (Join-Path $vs 'Common7/Tools/Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null

$flags = @(
    '/nologo', '/std:c++latest', '/permissive-', '/EHsc', '/utf-8', '/Zc:__cplusplus', '/O2', '/MT',
    '/DNDEBUG', '/DUNICODE', '/D_UNICODE', '/D_ENABLE_EXTENDED_ALIGNED_STORAGE',
    '/D_SILENCE_CXX23_ALIGNED_STORAGE_DEPRECATION_WARNING', '/D_SILENCE_CXX23_DENORM_DEPRECATION_WARNING',
    "/I$repo/Siv3D/include", "/I$repo/Siv3D/include/ThirdParty", "/I$repo/Siv3D/src",
    '/FISiv3D/Windows/Libraries.hpp'
)
$link = @(
    '/link', '/SUBSYSTEM:CONSOLE', '/MACHINE:X64', '/OPT:REF', '/OPT:ICF', "/LIBPATH:$lib",
    "/MAP:$out/audio-playback.map",
    '/MANIFEST:EMBED', "/MANIFESTINPUT:$repo/WindowsDesktop/codepage.manifest",
    'shell32.lib', 'gdi32.lib', 'advapi32.lib', 'user32.lib', 'ole32.lib', 'oleaut32.lib', 'uuid.lib', 'psapi.lib'
)
& cl.exe @flags "$PSScriptRoot/Main.cpp" "/Fo$out/Main.obj" "/Fe$out/audio-playback.exe" @link
if ($LASTEXITCODE -ne 0) { throw "Audio playback benchmark build failed (cl exit $LASTEXITCODE)." }
# Main.cpp includes the instrumented AudioDevice implementation ahead of the archive.
if (-not (Select-String -LiteralPath "$out/audio-playback.map" -Pattern 'start@AudioDevice@detail@s3d@@.*[\s\\/]Main\.obj\s*$' -Quiet)) {
    throw 'The linker map did not identify the instrumented AudioDevice::start() in Main.obj.'
}
Write-Host "Built $out/audio-playback.exe"
