@echo off
setlocal EnableExtensions
cd /d "%~dp0"
if /I "%VSCMD_ARG_TGT_ARCH%"=="x64" goto :tools
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vswhere%" goto :missing
for /f "usebackq tokens=*" %%D in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vcroot=%%D"
if not defined vcroot goto :missing
call "%vcroot%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
:tools
where cl >nul 2>nul || goto :missing
where rc >nul 2>nul || goto :missing
if not exist build mkdir build
rc /nologo /fo build\app.res app.rc || exit /b 1
pushd build
set "flags=/nologo /TC /std:c11 /O2 /MT /W4 /utf-8 /D_CRT_SECURE_NO_WARNINGS"
cl %flags% ..\tests\game_tests.c ..\src\game.c ..\src\save.c /Fe:GameTests.exe || goto :failed
GameTests.exe || goto :failed
cl %flags% ..\src\windows.c ..\src\screen.c ..\src\game.c ..\src\save.c app.res /Fe:CosmicCrumbs.exe /link /SUBSYSTEM:WINDOWS /MACHINE:X64 /MANIFEST:NO user32.lib gdi32.lib shell32.lib comdlg32.lib winmm.lib || goto :failed
copy /y ..\PLAY.txt PLAY.txt >nul || goto :failed
powershell -NoProfile -Command "Compress-Archive -LiteralPath 'CosmicCrumbs.exe','PLAY.txt' -DestinationPath 'Cosmic-Crumbs-1.0.0-Windows-x64.zip' -Force"
if errorlevel 1 goto :failed
popd
echo Ready: build\CosmicCrumbs.exe and build\Cosmic-Crumbs-1.0.0-Windows-x64.zip
exit /b 0
:failed
popd
exit /b 1
:missing
echo Install Visual Studio Build Tools with Desktop development with C++, MSVC x64/x86 tools and a Windows SDK.
exit /b 1
