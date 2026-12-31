@echo off
setlocal
set "zip=%~dp0Genesis-Windows-x64.zip"
set "app=%~dp0Genesis"
if not exist "%zip%" (
    echo Genesis-Windows-x64.zip fehlt im Ordner der BAT-Datei.
    pause
    exit /b 1
)
powershell.exe -NoProfile -Command "Expand-Archive -LiteralPath $env:zip -DestinationPath $env:app -Force -ErrorAction Stop" || goto error
start "" /D "%app%" "%app%\Genesis.exe" || goto error
exit /b 0
:error
echo Entpacken oder Starten fehlgeschlagen. Falls Genesis laeuft, bitte schliessen.
pause
exit /b 1
