param(
  [string]$Toolchain = ""
)
# Windows CI: MSVC x64 Release build, ctest, windeployqt portable zip.
$ErrorActionPreference = 'Stop'
git config --global core.autocrlf false

function CheckExit {
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$env:QT_QPA_PLATFORM = 'offscreen'
$configure = @(
  '-S', '.', '-B', 'build', '-G', 'Visual Studio 17 2022', '-A', 'x64',
  "-DCMAKE_PREFIX_PATH=$env:QT_ROOT_DIR"
)
# Sol Mail: pin the company-safe remote-LLM block ON in CI.
if (Select-String -Path CMakeLists.txt -Pattern 'SOL_MAIL_BLOCK_REMOTE_LLM' -Quiet) {
  $configure += '-DSOL_MAIL_BLOCK_REMOTE_LLM=ON'
}
if ($Toolchain -ne "") {
  $configure += "-DCMAKE_TOOLCHAIN_FILE=$Toolchain"
  $configure += "-DVCPKG_TARGET_TRIPLET=x64-windows"
}
cmake @configure
CheckExit
cmake --build build --config Release --parallel
CheckExit
ctest --test-dir build -C Release --output-on-failure
CheckExit
$env:QT_QPA_PLATFORM = ''

$exeDir = "build/Release"
& "$env:QT_ROOT_DIR/bin/windeployqt.exe" --release --no-translations `
  "$exeDir/sol-mail.exe"
CheckExit

$stage = "dist/sol-mail-win64"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item "$exeDir/*" $stage -Recurse -Force
Remove-Item "$stage/*.pdb" -ErrorAction SilentlyContinue
Remove-Item "$stage/*.lib" -ErrorAction SilentlyContinue
Remove-Item "$stage/*.exp" -ErrorAction SilentlyContinue
Compress-Archive -Path "$stage/*" -DestinationPath "sol-mail-win64.zip" -Force
CheckExit
Get-Item "sol-mail-win64.zip" | Select-Object FullName, Length
