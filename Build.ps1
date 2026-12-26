param([string]$Zig='zig', [string]$Target='MayaSwitch', [string]$Source='main.c')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 $env:ZIG_GLOBAL_CACHE_DIR = Join-Path (Split-Path $PSScriptRoot) '.cache-zig'
 $env:ZIG_LOCAL_CACHE_DIR = Join-Path (Split-Path $PSScriptRoot) '.cache-local'
 & $Zig cc -target x86_64-windows-gnu -std=c11 -Oz -s -Wall -Wextra -Wno-unused-parameter -DUNICODE -D_UNICODE -U_WIN32_WINNT -D_WIN32_WINNT=0x0A00 -municode '-Wl,--subsystem,windows' $Source app.rc -o "$Target.exe" -luser32 -lgdi32 -lshell32 -ladvapi32 -lcfgmgr32 -lhid -lcomdlg32 -ldwmapi
 if ($LASTEXITCODE -ne 0) {throw 'Build failed'}
} finally {Pop-Location}
