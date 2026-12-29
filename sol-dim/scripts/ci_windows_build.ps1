# Windows CI: MSVC x64 Release build, ctest, windeployqt portable zip.
$ErrorActionPreference = 'Stop'
git config --global core.autocrlf false

function CheckExit {
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$env:QT_QPA_PLATFORM = 'offscreen'
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_PREFIX_PATH="$env:QT_ROOT_DIR"
CheckExit
cmake --build build --config Release --parallel
CheckExit
ctest --test-dir build -C Release --output-on-failure
CheckExit

$exeDir = "build/Release"
& "$env:QT_ROOT_DIR/bin/windeployqt.exe" --release --no-translations `
  "$exeDir/SolDim.exe"
CheckExit
$smokeExe = Get-ChildItem -Path build/tests -Recurse -Filter sol_dim_smoke.exe `
  -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $smokeExe) { throw "sol_dim_smoke.exe not found under build/tests" }
$env:QT_QPA_PLATFORM = 'offscreen'
New-Item -ItemType Directory -Force scratch/sol_dim/smoke | Out-Null
& "$($smokeExe.FullName)" "scratch/sol_dim/smoke"
CheckExit
$env:QT_QPA_PLATFORM = ''

$stage = "dist/sol-dim-win64"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item "$exeDir/*" $stage -Recurse -Force
Remove-Item "$stage/*.pdb" -ErrorAction SilentlyContinue
Remove-Item "$stage/*.lib" -ErrorAction SilentlyContinue
Remove-Item "$stage/*.exp" -ErrorAction SilentlyContinue
Compress-Archive -Path "$stage/*" -DestinationPath "sol-dim-win64.zip" -Force
CheckExit
Get-Item "sol-dim-win64.zip" | Select-Object FullName, Length
