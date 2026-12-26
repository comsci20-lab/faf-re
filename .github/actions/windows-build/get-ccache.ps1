# Puts ccache into the folder $env:RUNNER_TEMP and prints the folder of its program. Version and digest are those of
# cmake/settings/tools.cmake; it stops at another file.
$ErrorActionPreference = "Stop"
$version = cmake "-DTOOL=ALL ccache RELEASE" -P cmake/ScfaTools.cmake
$wanted = cmake "-DTOOL=ALL ccache SHA256 windows-x64" -P cmake/ScfaTools.cmake
$name = "ccache-$version-windows-x86_64"
$zip = "$env:RUNNER_TEMP/$name.zip"
# curl, as Invoke-WebRequest does not ask again when the connection breaks.
$release = "https://github.com/ccache/ccache/releases/download/v$version"
curl.exe --retry 5 --retry-all-errors -fsSL -o $zip "$release/$name.zip"
if ($LASTEXITCODE) { throw "curl got no $name.zip, error $LASTEXITCODE" }
$digest = (Get-FileHash -Algorithm SHA256 $zip).Hash
if ($digest -ne $wanted) {
    # -ne takes both cases of the letters as one
    throw "$name.zip has the SHA-256 $digest, and cmake/settings/tools.cmake names '$wanted'"
}
Expand-Archive $zip $env:RUNNER_TEMP
"$env:RUNNER_TEMP\$name"
