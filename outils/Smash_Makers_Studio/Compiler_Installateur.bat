@echo off
cd /d "%~dp0"
set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" set "ISCC=%ProgramFiles%\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" set "ISCC=%ProgramFiles%\Inno Setup 7\ISCC.exe"
if not exist "%ISCC%" (echo ISCC.exe introuvable : installe Inno Setup 6. & pause & exit /b 1)
"%ISCC%" "%~dp0SmashMakersStudio.iss"
if errorlevel 1 (echo. & echo ECHEC de la compilation.) else (echo. & echo OK : installateur dans Sorties\Installateur & explorer "%~dp0Sorties\Installateur")
pause
