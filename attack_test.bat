@echo off
rem Final attack scene test.
rem   attack_test.bat 101100000   -> rooms 1, 3, 4 attack in order
rem   attack_test.bat             -> asks for the 9 digits
setlocal
cd /d "%~dp0"

call play.bat --build-only
if errorlevel 1 exit /b 1

set "POWERS=%~1"
:ask
if "%POWERS%"=="" set /p "POWERS=Powers (9 digits of 0/1, e.g. 101100000): "
if "%POWERS%"=="" goto ask

"x64\Release\WitchCastleTetris.exe" --attack %POWERS%
if errorlevel 1 pause
