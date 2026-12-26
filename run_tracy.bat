@echo off
rem Starts the Tracy profiler, in the release that the game is built with: the row `tracy` of cmake/settings/tools.cmake.
rem What is not in tools\tracy yet, or is of another release, is fetched and compared with its digest.
where cmake >nul 2>&1 || (
  echo This needs CMake in PATH, which docs/development/BUILDING.md says how to get.
  exit /b 1
)
cmake -P "%~dp0cmake\ScfaTracyProfiler.cmake" || exit /b 1
start "" "%~dp0tools\tracy\tracy-profiler.exe" %*
