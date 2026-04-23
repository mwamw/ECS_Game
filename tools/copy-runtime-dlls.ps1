# Copies required runtime DLLs into the build folder for running Game.exe on Windows.
# Usage:
#   pwsh -File tools/copy-runtime-dlls.ps1 -BuildDir "D:\\games\\opengl\\build" -MSYS2Root "C:\\msys64" -SDL2Bin "C:\\path\\to\\SDL2\\bin" -AssimpBin "D:\\games\\opengl\\extern\\assimp\\Release"

param(
    [Parameter(Mandatory=$true)] [string]$BuildDir,
    [Parameter(Mandatory=$false)] [string]$MSYS2Root = "C:\\msys64",
    [Parameter(Mandatory=$false)] [string]$SDL2Bin,
    [Parameter(Mandatory=$false)] [string]$AssimpBin = "D:\\games\\opengl\\extern\\assimp\\Release"
)

Write-Host "Copying runtime DLLs to" $BuildDir

if (!(Test-Path -Path $BuildDir)) {
    throw "BuildDir does not exist: $BuildDir"
}

# MSYS2 UCRT64 runtime DLLs (when built with g++ from MSYS2 ucrt64)
$ucrtBin = Join-Path $MSYS2Root "ucrt64\\bin"
if (Test-Path $ucrtBin) {
    $msysDlls = @(
        "libstdc++-6.dll",
        "libgcc_s_seh-1.dll",
        "libwinpthread-1.dll"
    )
    foreach ($dll in $msysDlls) {
        $src = Join-Path $ucrtBin $dll
        if (Test-Path $src) {
            Copy-Item -Path $src -Destination $BuildDir -Force
            Write-Host "Copied" $dll
        } else {
            Write-Host "Missing (skip):" $src
        }
    }
} else {
    Write-Host "MSYS2 ucrt64 bin not found at" $ucrtBin "— skipping MSYS runtime copies."
}

# SDL2 runtime
if ($SDL2Bin) {
    $sdlDll = Join-Path $SDL2Bin "SDL2.dll"
    if (Test-Path $sdlDll) {
        Copy-Item -Path $sdlDll -Destination $BuildDir -Force
        Write-Host "Copied SDL2.dll"
    } else {
        Write-Host "SDL2.dll not found at" $sdlDll
    }
} else {
    Write-Host "SDL2Bin not provided. If SDL2 is used, copy SDL2.dll manually."
}

# Assimp runtime (if using dynamic assimp)
if ($AssimpBin) {
    $assimpDlls = Get-ChildItem -Path $AssimpBin -Filter "assimp*.dll" -ErrorAction SilentlyContinue
    foreach ($dll in $assimpDlls) {
        Copy-Item -Path $dll.FullName -Destination $BuildDir -Force
        Write-Host "Copied" $dll.Name
    }
} else {
    Write-Host "AssimpBin not provided. Skip copying assimp DLLs."
}

Write-Host "Done. Try running Game.exe from" $BuildDir
