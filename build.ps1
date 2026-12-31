$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$env:BLOOD_CPU = 'generic'
$dir = Join-Path $PSScriptRoot 'dist'
New-Item $dir -ItemType Directory -Force | Out-Null
if ((blood --version) -notmatch '0\.0\.28\b') { throw 'Blood 0.0.28 required' }
foreach ($action in 'check','test','lint') {
    blood $action
    if ($LASTEXITCODE) { throw "blood $action failed" }
}
clang -O2 -std=c17 scale_test.c -o "$dir\scale_test.exe"
if ($LASTEXITCODE) { throw 'Scaling test compilation failed' }
& "$dir\scale_test.exe"
if ($LASTEXITCODE) { throw 'Scaling test failed' }
blood build --release --emit cdylib -o "$dir\genesis_core.dll"
if ($LASTEXITCODE) { throw 'Blood DLL failed' }
# Let the MSVC linker resolve SDK libraries via its library search paths.
clang -O2 -std=c17 windows.c -o "$dir\Genesis.exe" -Xlinker /subsystem:windows -Xlinker user32.lib -Xlinker gdi32.lib
if ($LASTEXITCODE) { throw 'Win32 host failed' }
$test = Start-Process "$dir\Genesis.exe" -ArgumentList '--smoke' -PassThru
if (!$test.WaitForExit(30000)) { $test.Kill(); throw 'Smoke test timed out' }
if ($test.ExitCode -ne 0) { throw "Smoke test failed ($($test.ExitCode))" }
Copy-Item .agents/skills/blood/LICENSE,Genesis.html -Destination $dir
