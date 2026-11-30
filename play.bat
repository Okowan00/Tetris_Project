@echo off
rem Build what changed (Release x64), then run the game.
rem   play.bat --mute   -> run without sound
setlocal
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "MSBUILD="
if exist "%VSWHERE%" for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do if not defined MSBUILD set "MSBUILD=%%i"
if not defined MSBUILD if exist "%VSWHERE%" for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -prerelease -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do if not defined MSBUILD set "MSBUILD=%%i"
if not defined MSBUILD (
    echo Visual Studio 2022 ^(C++^) was not found.
    pause
    exit /b 1
)

echo Building...
"%MSBUILD%" WitchCastleTetris.sln /p:Configuration=Release /p:Platform=x64 /v:q /nologo
if errorlevel 1 (
    echo.
    echo Build failed. Close the game if it is already running, or check the errors above.
    pause
    exit /b 1
)

if "%~1"=="--build-only" exit /b 0
"x64\Release\WitchCastleTetris.exe" %*
if errorlevel 1 pause
