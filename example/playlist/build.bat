@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

set VSDIR=
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -prerelease -products * -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (
	echo 未检测到 Visual Studio
	exit /b 1
)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1

cl /nologo /LD /MT /std:c17 /utf-8 /W4 /WX /O2 /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN ^
	/I. /I..\..\include playlist.c /Fe:playlist.dll /link shlwapi.lib || exit /b 1
del /q playlist.obj playlist.lib playlist.exp >nul 2>&1
echo 编译完成：playlist.dll
exit /b 0
