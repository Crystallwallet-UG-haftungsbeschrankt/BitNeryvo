param([Parameter(Mandatory=$true)][string]$SdkPath,[Parameter(Mandatory=$true)][string]$ToolchainBin,[Parameter(Mandatory=$true)][string]$PicotoolCmakeDir,[string]$CMake="cmake",[string]$Ninja="ninja")
$ErrorActionPreference='Stop'
$env:PICO_SDK_PATH=$SdkPath
& $CMake -S $PSScriptRoot -B (Join-Path $PSScriptRoot 'build') -G Ninja "-DCMAKE_MAKE_PROGRAM=$Ninja" "-DPICO_TOOLCHAIN_PATH=$ToolchainBin" "-Dpicotool_DIR=$PicotoolCmakeDir" -DCMAKE_BUILD_TYPE=MinSizeRel
if($LASTEXITCODE -ne 0){throw 'Configure failed'}
& $CMake --build (Join-Path $PSScriptRoot 'build') --parallel 4
if($LASTEXITCODE -ne 0){throw 'Build failed'}
