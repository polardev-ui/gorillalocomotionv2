@echo off
setlocal
set "SRC=%~dp0GorillaLocomotion"
set "PROJ=%~1"
if "%PROJ%"=="" (
  echo Gorilla Locomotion for Unreal Engine by Polar ^(@lmaopolar^)
  echo.
  echo Drag your .uproject file onto this installer.
  pause
  exit /b 1
)
if /I not "%~x1"==".uproject" (
  echo That is not a .uproject file.
  pause
  exit /b 1
)
set "DEST=%~dp1Plugins\GorillaLocomotion"
if exist "%DEST%" rmdir /s /q "%DEST%"
xcopy "%SRC%" "%DEST%\" /e /i /y /q >nul
echo Installed Gorilla Locomotion by Polar (@lmaopolar) into:
echo %DEST%
echo.
echo Open your project. If Unreal asks to rebuild GorillaLocomotion, click Yes.
pause
