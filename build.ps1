# Build TDCombatDemo with Qt6 (MSYS2 UCRT64)
$env:PATH = "D:\msys64\ucrt64\bin;C:\Windows\System32;C:\Windows"
Set-Location "d:\td-game\final"

# Generate Makefile
& "D:\msys64\ucrt64\bin\qmake6.exe" TDCombatDemo.pro
if ($LASTEXITCODE -ne 0) { throw "qmake failed" }

# Build
& "D:\msys64\ucrt64\bin\mingw32-make.exe" -j4
if ($LASTEXITCODE -ne 0) { throw "Build failed" }

Write-Host "Build SUCCESS! -> bin\TDCombatDemo.exe" -ForegroundColor Green
