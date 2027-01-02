# Puts LLVM $env:LLVM_VERSION for $env:LLVM_PROCESSOR (x86_64 without it, or aarch64) into llvm-installer, unless the cache left it there whole, and prints its path: the
# archive, or for a commit with a release before 23 the installer. Stops when the download is not the file whose digest
# cmake/settings/tools.cmake has.
$ErrorActionPreference = "Stop"
$processor = "x86_64"
if ($env:LLVM_PROCESSOR) { $processor = $env:LLVM_PROCESSOR }
$packed = "zst"
if ($processor -eq "aarch64") { $packed = "xz" } # GitHub's image for ARM64 has no zstd, and CMake opens this one
$name = "clang+llvm-$env:LLVM_VERSION-$processor-pc-windows-msvc.tar.$packed"
if ([version]$env:LLVM_VERSION -lt [version]"23.0") {
    $name = "LLVM-$env:LLVM_VERSION-win64.exe"
}
$file = "llvm-installer/$name"
# -ne takes both cases of the letters as one
if (-not (Test-Path $file) -or (Get-FileHash -Algorithm SHA256 $file).Hash -ne $env:LLVM_SHA256) {
    New-Item -ItemType Directory -Force llvm-installer | Out-Null
    $release = "https://github.com/llvm/llvm-project/releases/download/llvmorg-$env:LLVM_VERSION"
    # A server that refuses for the moment, or a connection that breaks, is asked again.
    curl.exe --retry 5 --retry-all-errors --speed-limit 1 --speed-time 300 -fsSL -o "$file.part" "$release/$name"
    if ($LASTEXITCODE -ne 0) { throw "$release/$name cannot be downloaded: curl ended with $LASTEXITCODE" }
    $digest = (Get-FileHash -Algorithm SHA256 "$file.part").Hash
    if ($digest -ne $env:LLVM_SHA256) {
        Remove-Item "$file.part"
        throw "$name has the SHA-256 $digest, and cmake/settings/tools.cmake names '$env:LLVM_SHA256'"
    }
    Move-Item -Force "$file.part" $file
}
$file
