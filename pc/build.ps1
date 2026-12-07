$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $scriptDir "build"
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    throw "Visual Studio Installer (vswhere.exe) not found."
}
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    $vsPath = & $vswhere -latest -products * -property installationPath
}
$vcvars = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"
if (-not (Test-Path $vcvars)) {
    throw "vcvars64.bat not found at $vcvars"
}

$cmd = @"
call "$vcvars" >nul
if errorlevel 1 exit /b 1
echo === 1. Compiling Pure C Protocol Unit Tests ===
cl /nologo /TC /std:c17 /W4 /WX /O2 /Fe:"$buildDir\test_protocol.exe" /Fo:"$buildDir\\" "$scriptDir\bj_protocol.c" "$scriptDir\test_protocol.c"
if errorlevel 1 exit /b 1
"$buildDir\test_protocol.exe"
if errorlevel 1 exit /b 1

echo === 2. Compiling App Version Resource ===
rc /nologo /fo "$buildDir\app.res" "$scriptDir\app.rc"
if errorlevel 1 exit /b 1

echo === 3. Compiling Pure C BojiaLedPC.exe (v1.0.0) ===
cl /nologo /TC /std:c17 /W4 /WX /O2 /DUNICODE /D_UNICODE /Fe:"$buildDir\BojiaLedPC.exe" /Fo:"$buildDir\\" "$scriptDir\bj_protocol.c" "$scriptDir\bj_storage.c" "$scriptDir\bj_ble_win.c" "$scriptDir\main.c" /link "$buildDir\app.res" /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comctl32.lib comdlg32.lib shell32.lib ole32.lib advapi32.lib runtimeobject.lib
if errorlevel 1 exit /b 1
copy /Y "$buildDir\BojiaLedPC.exe" "$buildDir\BojiaLedPC-1.0.0-Portable.exe" >nul
if errorlevel 1 exit /b 1

echo === 4. Compiling Pure C Windows Installer (BojiaLedPC-1.0.0-Setup.exe) ===
rc /nologo /i "$scriptDir" /fo "$buildDir\installer.res" "$scriptDir\installer.rc"
if errorlevel 1 exit /b 1
cl /nologo /TC /std:c17 /W4 /WX /O2 /DUNICODE /D_UNICODE /Fe:"$buildDir\BojiaLedPC-1.0.0-Setup.exe" /Fo:"$buildDir\\" "$scriptDir\installer.c" /link "$buildDir\installer.res" /SUBSYSTEM:WINDOWS user32.lib shell32.lib ole32.lib advapi32.lib
if errorlevel 1 exit /b 1

echo === Build succeeded! ===
"@

$batPath = Join-Path $buildDir "run_build.bat"
Set-Content -Path $batPath -Value $cmd -Encoding ASCII
& cmd.exe /c $batPath
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}
