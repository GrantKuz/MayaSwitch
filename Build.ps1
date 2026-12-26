param([string]$Zig='zig', [string]$Target='MayaSwitch', [string]$Source='main.c',
      [ValidateSet('EN','RU')][string]$Language='EN')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 $env:ZIG_GLOBAL_CACHE_DIR = Join-Path (Split-Path $PSScriptRoot) '.cache-zig'
 $env:ZIG_LOCAL_CACHE_DIR = Join-Path (Split-Path $PSScriptRoot) '.cache-local'
 $lang = $Language.ToUpperInvariant()
 $outDir = Join-Path $PSScriptRoot "bin\$lang"
 $null = New-Item -ItemType Directory -Force -Path $outDir
 $flags = @()
 $resources = 'app.rc'
 if ($lang -eq 'RU') {
   $flags = @('-DMAYA_RU=1')
   $resources = 'app-ru.rc'
 }
 & $Zig cc -target x86_64-windows-gnu -std=c11 -Oz -s -Wall -Wextra -Wno-unused-parameter -DUNICODE -D_UNICODE -U_WIN32_WINNT -D_WIN32_WINNT=0x0A00 -municode '-Wl,--subsystem,windows' @flags $Source $resources -o "$outDir\$Target.exe" -luser32 -lgdi32 -lshell32 -ladvapi32 -lcfgmgr32 -lhid -lcomdlg32 -ldwmapi
 if ($LASTEXITCODE -ne 0) {throw 'Build failed'}
} finally {Pop-Location}
