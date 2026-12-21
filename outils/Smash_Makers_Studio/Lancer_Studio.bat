@echo off
cd /d "%~dp0"
del studio_erreur.txt 2>nul
start "" /min powershell.exe -NoProfile -ExecutionPolicy Bypass -STA -WindowStyle Hidden -Command "& { try { & '%~dp0SmashMakersStudio.ps1' } catch { $_ | Out-String | Set-Content '%~dp0studio_erreur.txt' } }"
