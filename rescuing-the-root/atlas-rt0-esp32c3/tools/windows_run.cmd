@echo off
setlocal
cd /d "%~dp0.."
if exist ".desktop-python\Scripts\python.exe" goto ready
where py >nul 2>nul
if not errorlevel 1 (
  py -3 -m venv ".desktop-python"
) else (
  python -m venv ".desktop-python"
)
if errorlevel 1 goto failed
:ready
if exist ".desktop-python\ATLAS_READY" goto run
echo Installing desktop tools. Internet is needed on the first run.
".desktop-python\Scripts\python.exe" -m pip install -r "tools\requirements.txt"
if errorlevel 1 goto failed
echo ready>".desktop-python\ATLAS_READY"
:run
".desktop-python\Scripts\python.exe" "tools\desktop.py" %1
if errorlevel 1 goto failed
pause
exit /b 0
:failed
echo.
echo Could not complete the action. Read the error above and START_HERE.html.
echo Python 3.14 from python.org is recommended; a data USB cable is required.
pause
exit /b 1
