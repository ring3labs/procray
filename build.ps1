$ErrorActionPreference = 'Stop'

$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $Root 'build'
$ObjDir = Join-Path $BuildDir 'obj'
$DepsDir = Join-Path $BuildDir 'deps\webview2'
$WebView2Ver = '1.0.4370.26'
$WebView2Header = Join-Path $DepsDir 'build\native\include\WebView2.h'
$WebView2StaticLib = Join-Path $DepsDir 'build\native\x64\WebView2LoaderStatic.lib'

New-Item -ItemType Directory -Path $ObjDir -Force | Out-Null

# 1. Fetch official Microsoft.Web.WebView2 NuGet package if missing
if (-not (Test-Path $WebView2Header) -or -not (Test-Path $WebView2StaticLib)) {
    Write-Host "[ProcRay] Fetching Microsoft.Web.WebView2 $WebView2Ver from NuGet..." -ForegroundColor Cyan
    New-Item -ItemType Directory -Path $DepsDir -Force | Out-Null
    $Nupkg = Join-Path $BuildDir "webview2.$WebView2Ver.zip"
    $Url = "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/$WebView2Ver/microsoft.web.webview2.$WebView2Ver.nupkg"
    Invoke-WebRequest -Uri $Url -OutFile $Nupkg -UseBasicParsing
    Expand-Archive -Path $Nupkg -DestinationPath $DepsDir -Force
    Remove-Item $Nupkg -Force
}

if (-not (Test-Path $WebView2Header) -or -not (Test-Path $WebView2StaticLib)) {
    throw "Failed to locate WebView2.h or WebView2LoaderStatic.lib inside $DepsDir"
}

# 2. Locate MSVC x64 toolchain via vswhere
$VsWhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $VsWhere)) {
    throw "vswhere.exe not found. Install Visual Studio 2022 Build Tools with C++ workload."
}
$VsPath = & $VsWhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $VsPath) {
    throw "MSVC x64 C++ Build Tools not found."
}
$VcVars = Join-Path $VsPath 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path $VcVars)) {
    throw "vcvars64.bat not found at $VcVars"
}

$WebView2Inc = Join-Path $DepsDir 'build\native\include'
$OutExe = Join-Path $BuildDir 'procray.exe'
$ResFile = Join-Path $ObjDir 'procray.res'

$Sources = @(
    'src\main.cpp',
    'src\core\process_scanner.cpp',
    'src\core\port_scanner.cpp',
    'src\core\lock_scanner.cpp',
    'src\core\icon_cache.cpp',
    'src\core\hardware_monitor.cpp',
    'src\core\settings.cpp',
    'src\core\updater.cpp',
    'src\cli\cli_runner.cpp',
    'src\cli\mcp_server.cpp',
    'src\gui\tray_icon_renderer.cpp',
    'src\gui\main_window.cpp'
) | ForEach-Object { "`"$(Join-Path $Root $_)`"" }

$SrcList = $Sources -join ' '
$Libs = @(
    "`"$WebView2StaticLib`"",
    'user32.lib', 'gdi32.lib', 'shell32.lib', 'ole32.lib', 'oleaut32.lib',
    'uuid.lib', 'shlwapi.lib', 'advapi32.lib', 'dwmapi.lib', 'iphlpapi.lib',
    'ws2_32.lib', 'rstrtmgr.lib', 'psapi.lib', 'version.lib', 'windowscodecs.lib',
    'winhttp.lib', 'bcrypt.lib', 'dxgi.lib', 'pdh.lib', 'powrprof.lib', 'wbemuuid.lib'
) -join ' '

$BatchFile = Join-Path $BuildDir 'compile_msvc.cmd'
$BatchContent = @"
@echo off
call "$VcVars" >nul
if errorlevel 1 exit /b 1

echo [ProcRay] Compiling Win32 resources (icon + DPI manifest + version info)...
rc.exe /nologo /fo "$ResFile" /I "$Root\src" "$Root\src\procray.rc"
if errorlevel 1 exit /b 1

echo [ProcRay] Compiling and linking Release x64 procray.exe (static CRT /MT)...
cl.exe /nologo /std:c++20 /O2 /GL /EHsc /MT /utf-8 /W4 /WX- ^
  /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /DNDEBUG ^
  /I "$Root\src" /I "$WebView2Inc" ^
  /Fo"$ObjDir\\" /Fe"$OutExe" ^
  $SrcList "$ResFile" ^
  /link /LTCG /OPT:REF /OPT:ICF /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup /NODEFAULTLIB:MSVCRT $Libs
if errorlevel 1 exit /b 1

echo [ProcRay] Checking binary DLL dependencies (portability check)...
dumpbin.exe /nologo /dependents "$OutExe"
"@

Set-Content -Path $BatchFile -Value $BatchContent -Encoding ASCII
& cmd.exe /c "`"$BatchFile`""
if ($LASTEXITCODE -ne 0) {
    throw "MSVC build failed with exit code $LASTEXITCODE"
}

$SizeKB = [math]::Round((Get-Item $OutExe).Length / 1KB, 1)
Write-Host "[ProcRay] Built successfully: $OutExe ($SizeKB KB)" -ForegroundColor Green
