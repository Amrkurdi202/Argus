# Builds Argus (Release | x64), runs core tests, creates portable ZIP, and compiles single-file ArgusSetup.exe
param(
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$msbuild = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\amd64\MSBuild.exe" | Select-Object -First 1

if (-not $msbuild) {
    throw "MSBuild.exe not found. Ensure Visual Studio with C++ Desktop tools is installed."
}

Write-Host "[1/4] Building SysPulse.sln ($Configuration | x64)..." -ForegroundColor Cyan
& $msbuild "$root\SysPulse.sln" /p:Configuration=$Configuration /p:Platform=x64 /m /v:minimal
if ($LASTEXITCODE -ne 0) { throw "Build failed with exit code $LASTEXITCODE" }

Write-Host "[2/4] Running SysPulse.Tests.exe..." -ForegroundColor Cyan
& "$root\build\x64\$Configuration\SysPulse.Tests.exe"
if ($LASTEXITCODE -ne 0) { throw "Core tests failed with exit code $LASTEXITCODE" }

Write-Host "[3/4] Creating clean portable ZIP (excluding .pdb/.lib/.exp)..." -ForegroundColor Cyan
$appDir = "$root\build\x64\$Configuration\SysPulse.App"
$stageDir = "$root\build\stage_argus"
$zipPath = "$root\build\Argus-x64-Portable.zip"
if (Test-Path $stageDir) { Remove-Item $stageDir -Recurse -Force }
if (Test-Path $zipPath) { Remove-Item $zipPath -Force }

Copy-Item -Path $appDir -Destination $stageDir -Recurse
Get-ChildItem -Path $stageDir -File | Where-Object { $_.Extension -in '.pdb','.lib','.exp','.winmd' -or $_.Name -eq 'SysPulse.App.exe' } | Remove-Item -Force

Compress-Archive -Path "$stageDir\*" -DestinationPath $zipPath -CompressionLevel Optimal
Remove-Item $stageDir -Recurse -Force
$zipMB = [math]::Round((Get-Item $zipPath).Length / 1MB, 2)
Write-Host "  Portable ZIP: $zipPath ($zipMB MB)" -ForegroundColor Green

Write-Host "[4/4] Building single-file ArgusSetup.exe installer..." -ForegroundColor Cyan
& $msbuild "$root\src\Argus.Installer\Argus.Installer.vcxproj" /p:Configuration=Release /p:Platform=x64 /m /v:minimal
if ($LASTEXITCODE -ne 0) { throw "Installer build failed with exit code $LASTEXITCODE" }

$setupPath = "$root\build\ArgusSetup.exe"
$setupPdb = "$root\build\ArgusSetup.pdb"
if (Test-Path $setupPdb) { Remove-Item $setupPdb -Force }
$setupMB = [math]::Round((Get-Item $setupPath).Length / 1MB, 2)

# Generate SHA256SUMS.txt for GitHub Releases verification
$sumsPath = "$root\build\SHA256SUMS.txt"
$hSetup = (Get-FileHash -Path $setupPath -Algorithm SHA256).Hash.ToLower()
$hZip   = (Get-FileHash -Path $zipPath   -Algorithm SHA256).Hash.ToLower()
@(
    "$hSetup  ArgusSetup.exe"
    "$hZip  Argus-x64-Portable.zip"
) | Set-Content -Path $sumsPath -Encoding ASCII

Write-Host "Done! Release artifacts ready:" -ForegroundColor Green
Write-Host "  Installer : $setupPath ($setupMB MB)" -ForegroundColor Green
Write-Host "  Portable  : $zipPath ($zipMB MB)" -ForegroundColor Green
Write-Host "  Checksums : $sumsPath" -ForegroundColor Green
