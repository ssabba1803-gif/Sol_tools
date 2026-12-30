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
if ($LASTEXITCODE -ne 0) {
  Write-Host '--- failed test detail (verbose rerun) ---'
  ctest --test-dir build -C Release --rerun-failed --output-on-failure -V
  exit 1
}
$env:QT_QPA_PLATFORM = ''

$exeDir = "build/Release"
& "$env:QT_ROOT_DIR/bin/windeployqt.exe" --release --no-translations `
  "$exeDir/sol-editor.exe"
CheckExit

$stage = "dist/sol-editor-win64"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item "$exeDir/*" $stage -Recurse -Force
Remove-Item "$stage/*.pdb" -ErrorAction SilentlyContinue
Remove-Item "$stage/*.lib" -ErrorAction SilentlyContinue
Remove-Item "$stage/*.exp" -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force "$stage/icons" | Out-Null
Copy-Item "resources/icons/sol_editor_256.png" "$stage/icons/" -Force
Copy-Item "resources/icons/sol_editor.ico" "$stage/icons/" -Force
Compress-Archive -Path "$stage/*" -DestinationPath "sol-editor-win64.zip" -Force
CheckExit
Get-Item "sol-editor-win64.zip" | Select-Object FullName, Length
