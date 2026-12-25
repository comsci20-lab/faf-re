# Puts the installer of LLVM $env:LLVM_VERSION into llvm-installer, unless the cache left it there whole, and prints its
# path. Stops when the download is not the file whose digest cmake/settings/tools.cmake has.
$ErrorActionPreference = "Stop"
$name = "LLVM-$env:LLVM_VERSION-win64.exe"
$exe = "llvm-installer/$name"
# -ne takes both cases of the letters as one
if (-not (Test-Path $exe) -or (Get-FileHash -Algorithm SHA256 $exe).Hash -ne $env:LLVM_SHA256) {
    New-Item -ItemType Directory -Force llvm-installer | Out-Null
    $release = "https://github.com/llvm/llvm-project/releases/download/llvmorg-$env:LLVM_VERSION"
    Invoke-WebRequest "$release/$name" -OutFile "$exe.part"
    $digest = (Get-FileHash -Algorithm SHA256 "$exe.part").Hash
    if ($digest -ne $env:LLVM_SHA256) {
        Remove-Item "$exe.part"
        throw "$name has the SHA-256 $digest, and cmake/settings/tools.cmake names '$env:LLVM_SHA256'"
    }
    Move-Item -Force "$exe.part" $exe
}
$exe
