@echo off
setlocal
set "app=%LOCALAPPDATA%\BloodDemo\Genesis"
set "zip=%TEMP%\Genesis-%RANDOM%-%RANDOM%.zip"
echo Lade Genesis herunter...
curl.exe -fsSL "https://raw.githubusercontent.com/DEXRAY/bloodDemo/main/Genesis-Windows-x64.zip" -o "%zip%" || goto error
powershell.exe -NoProfile -Command "Expand-Archive -LiteralPath $env:zip -DestinationPath $env:app -Force -ErrorAction Stop" || goto error
del /q "%zip%"
start "" /D "%app%" "%app%\Genesis.exe"
exit /b
:error
if exist "%zip%" del /q "%zip%"
echo Download oder Entpacken fehlgeschlagen. Falls Genesis laeuft, bitte schliessen.
pause
exit /b 1
