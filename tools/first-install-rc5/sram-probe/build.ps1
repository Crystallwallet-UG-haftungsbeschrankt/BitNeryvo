param([Parameter(Mandatory=$true)][string]$SdkPath,[Parameter(Mandatory=$true)][string]$ToolchainBin,[Parameter(Mandatory=$true)][string]$PicotoolCmakeDir,[string]$CMake="cmake",[string]$Ninja="ninja")
$ErrorActionPreference='Stop'
$previousEpoch = $env:SOURCE_DATE_EPOCH
$previousSdk = $env:PICO_SDK_PATH
try {
    # The pinned diagnostic contains the Pico SDK build date (4 December 2026).
    $env:SOURCE_DATE_EPOCH = '1796385600'
    $env:PICO_SDK_PATH=$SdkPath
    & $CMake -S $PSScriptRoot -B (Join-Path $PSScriptRoot 'build') -G Ninja "-DCMAKE_MAKE_PROGRAM=$Ninja" "-DPICO_TOOLCHAIN_PATH=$ToolchainBin" "-Dpicotool_DIR=$PicotoolCmakeDir" -DCMAKE_BUILD_TYPE=MinSizeRel
    if($LASTEXITCODE -ne 0){throw 'Configure failed'}
    & $CMake --build (Join-Path $PSScriptRoot 'build') --parallel 4
    if($LASTEXITCODE -ne 0){throw 'Build failed'}
} finally {
    $env:PICO_SDK_PATH = $previousSdk
    $env:SOURCE_DATE_EPOCH = $previousEpoch
}
