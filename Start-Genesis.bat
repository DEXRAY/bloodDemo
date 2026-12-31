@echo off
setlocal
set "zip=%~dp0Genesis-Windows-x64.zip"
set "app=%~dp0Genesis"
if not exist "%zip%" (
    curl.exe -fsSL "https://raw.githubusercontent.com/DEXRAY/bloodDemo/main/Genesis-Windows-x64.zip" -o "%zip%.part" || goto error
    move /y "%zip%.part" "%zip%" >nul || goto error
)
powershell.exe -NoProfile -Command "Expand-Archive -LiteralPath $env:zip -DestinationPath $env:app -Force -ErrorAction Stop" || goto error
start "" /D "%app%" "%app%\Genesis.exe"
exit /b
:error
echo Download oder Entpacken fehlgeschlagen. Falls Genesis laeuft, bitte schliessen.
pause
exit /b 1
