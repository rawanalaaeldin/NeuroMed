@echo off
cd /d "%~dp0Run_App"
NeuroMedTests.exe
if errorlevel 1 goto failed
NeuroMed.exe --demo
if errorlevel 1 goto failed
NeuroMedGUIActionTests.exe
if errorlevel 1 goto failed
echo All three verification programs passed.
pause
exit /b 0
:failed
echo Verification failed.
pause
exit /b 1
