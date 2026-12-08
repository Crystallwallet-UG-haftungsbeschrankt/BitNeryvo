# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
# Rebuild the public RC5 DIY profile on Windows x64. No signing or device access.
param(
    [Parameter(Mandatory=$true)][string]$OutDir,
    [string]$CacheDir = (Join-Path $env:TEMP 'bitneryvo-rc5-pinned'),
    [string]$Python = 'python'
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

if (-not [Environment]::Is64BitOperatingSystem -or -not $IsWindows) {
    throw 'This pinned build entry requires Windows x64.'
}
# Keep runner-level overrides out of pip, CMake, GCC and the Pico SDK.
foreach ($entry in @(Get-ChildItem Env:)) {
    $name = $entry.Name.ToUpperInvariant()
    if ($name -in @('CC','CXX','CPP','AS','AR','LD','NM','RANLIB','STRIP','OBJCOPY','OBJDUMP',
                    'CFLAGS','CXXFLAGS','CPPFLAGS','ASMFLAGS','LDFLAGS','CPATH',
                    'C_INCLUDE_PATH','CPLUS_INCLUDE_PATH','LIBRARY_PATH',
                    'GCC_EXEC_PREFIX','COMPILER_PATH') -or
        $name.StartsWith('CMAKE_') -or $name.StartsWith('PICO_') -or
        $name.StartsWith('PYTHON') -or $name.StartsWith('PIP_') -or
        $name.StartsWith('GIT_')) {
        Remove-Item -LiteralPath "Env:$($entry.Name)"
    }
}
$repo = Split-Path $PSScriptRoot -Parent
$lock = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'build-lock.json') -Raw | ConvertFrom-Json
if ($lock.schema -ne 'bitneryvo-rc5-public-build-lock-v1' -or $lock.platform -ne 'windows-x64') {
    throw 'Unsupported RC5 build lock.'
}
$out = [IO.Path]::GetFullPath($OutDir)
$cache = [IO.Path]::GetFullPath($CacheDir)
$toolRoot = "$out.tools"
if ($toolRoot.Length -gt 45) {
    throw 'Use a short OutDir near the drive root (for example C:\bn-a); Arm GCC on Windows has a path length limit.'
}
if ($out -eq $cache -or $out.StartsWith($cache + [IO.Path]::DirectorySeparatorChar) -or
    $cache.StartsWith($out + [IO.Path]::DirectorySeparatorChar)) {
    throw 'OutDir and CacheDir must not overlap.'
}
if ((Test-Path -LiteralPath $out) -and @(Get-ChildItem -LiteralPath $out -Force).Count) {
    throw "OutDir must be empty: $out"
}
if (Test-Path -LiteralPath $toolRoot) { throw "Tool root must not exist: $toolRoot" }
New-Item -ItemType Directory -Force -Path $cache | Out-Null

function Invoke-CheckedDownload([string]$Name, [string]$Url, [string]$Sha256) {
    $path = Join-Path $cache $Name
    if (Test-Path -LiteralPath $path) {
        $actual = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
        if ($actual -eq $Sha256) { return $path }
        Remove-Item -LiteralPath $path -Force
    }
    $partial = "$path.partial"
    if (Test-Path -LiteralPath $partial) { Remove-Item -LiteralPath $partial -Force }
    Invoke-WebRequest -Uri $Url -OutFile $partial
    $actual = (Get-FileHash -LiteralPath $partial -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $Sha256) {
        Remove-Item -LiteralPath $partial -Force
        throw "SHA-256 mismatch for $Name`: $actual"
    }
    Move-Item -LiteralPath $partial -Destination $path
    return $path
}

$version = (& $Python -c 'import sys,struct; print("%d.%d.%d %d" % (*sys.version_info[:3],struct.calcsize("P")*8))')
if ($LASTEXITCODE -ne 0 -or $version.Trim() -ne "$($lock.python) 64") {
    throw "Python $($lock.python) x64 is required (pass -Python)."
}

# Wheel hashes are for Windows x64/cp313. pip verifies before installation.
$requirements = Join-Path $cache 'requirements-cp313-win_amd64.txt'
@($lock.wheels | ForEach-Object { "$($_.name)==$($_.version) --hash=sha256:$($_.sha256)" }) |
    Set-Content -LiteralPath $requirements -Encoding ascii
$wheels = Join-Path $cache 'wheels'
New-Item -ItemType Directory -Force -Path $wheels | Out-Null
& $Python -m pip download --only-binary=:all: --no-deps --require-hashes -r $requirements --dest $wheels
if ($LASTEXITCODE -ne 0) { throw 'Pinned wheel download failed.' }
foreach ($wheel in $lock.wheels) {
    $wheelPath = Join-Path $wheels $wheel.filename
    if (-not (Test-Path -LiteralPath $wheelPath) -or
        (Get-FileHash -LiteralPath $wheelPath -Algorithm SHA256).Hash.ToLowerInvariant() -ne $wheel.sha256) {
        throw "Pinned wheel hash mismatch: $($wheel.filename)"
    }
}
New-Item -ItemType Directory -Path $toolRoot | Out-Null
$venv = Join-Path $toolRoot 'venv-cp313'
& $Python -m venv $venv
if ($LASTEXITCODE -ne 0) { throw 'Python venv creation failed.' }
$venvPython = Join-Path $venv 'Scripts/python.exe'
& $venvPython -m pip install --no-index --find-links $wheels --no-deps --require-hashes -r $requirements
if ($LASTEXITCODE -ne 0) { throw 'Pinned wheel installation failed.' }

$armZip = Invoke-CheckedDownload $lock.archives.arm_gnu.filename $lock.archives.arm_gnu.url $lock.archives.arm_gnu.sha256
$picotoolZip = Invoke-CheckedDownload $lock.archives.picotool.filename $lock.archives.picotool.url $lock.archives.picotool.sha256
$pioasmZip = Invoke-CheckedDownload $lock.archives.pioasm.filename $lock.archives.pioasm.url $lock.archives.pioasm.sha256
$sparrow = Invoke-CheckedDownload $lock.archives.sparrow_icon.filename $lock.archives.sparrow_icon.url $lock.archives.sparrow_icon.sha256

$armRoot = Join-Path $toolRoot 'arm'
$toolsRoot = Join-Path $toolRoot 'pico-tools'
$arm = Join-Path $armRoot 'arm-gnu-toolchain-13.2.Rel1-mingw-w64-i686-arm-none-eabi'
Expand-Archive -LiteralPath $armZip -DestinationPath $armRoot
Expand-Archive -LiteralPath $picotoolZip -DestinationPath $toolsRoot
Expand-Archive -LiteralPath $pioasmZip -DestinationPath $toolsRoot -Force

$sdk = Join-Path $toolRoot 'pico-sdk'
$sdkCommit = $lock.git.pico_sdk.commit
$tinyusbCommit = $lock.git.tinyusb.commit
& git clone --depth 1 --branch $lock.git.pico_sdk.tag --no-checkout $lock.git.pico_sdk.url $sdk
if ($LASTEXITCODE -ne 0) { throw 'Pico SDK clone failed.' }
& git -C $sdk checkout --detach $sdkCommit
if ($LASTEXITCODE -ne 0) { throw 'Pinned Pico SDK checkout failed.' }
& git -C $sdk submodule update --init --depth 1 $lock.git.tinyusb.path
if ($LASTEXITCODE -ne 0) { throw 'Pinned TinyUSB checkout failed.' }
if ((& git -C $sdk rev-parse HEAD).Trim() -ne $sdkCommit -or
    (& git -C (Join-Path $sdk $lock.git.tinyusb.path) rev-parse HEAD).Trim() -ne $tinyusbCommit -or
    (& git -C $sdk status --porcelain --untracked-files=all) -or
    (& git -C (Join-Path $sdk $lock.git.tinyusb.path) status --porcelain --untracked-files=all)) {
    throw 'Pico SDK or TinyUSB is not at the expected clean commit.'
}

$cmake = Join-Path $venv 'Scripts/cmake.exe'
$ninja = Join-Path $venv 'Scripts/ninja.exe'
& $venvPython (Join-Path $PSScriptRoot 'build_diy.py') `
    --out-dir $out --artwork-dir (Join-Path $repo 'artwork/interface') `
    --sparrow-png $sparrow --sdk $sdk --cmake $cmake --ninja $ninja `
    --toolchain-dir $arm --picotool-dir (Join-Path $toolsRoot 'picotool') `
    --pioasm-dir (Join-Path $toolsRoot 'pioasm')
if ($LASTEXITCODE -ne 0) { throw 'RC5 DIY build failed.' }
