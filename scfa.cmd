@echo off
rem scfa <command> [arguments], from any folder, in cmd and in PowerShell: a command of
rem cmake/launch/scfa.cmake, which gets every argument as it is. `scfa help` lists the commands,
rem `scfa help <command>` explains one; the texts are at the heads of cmake/launch/scfa.cmake and
rem cmake/launch/commands/<command>.cmake. The exit status is the command's.
rem
rem Needs:  CMake and Ninja, from PATH or else the copies that Visual Studio and its Build Tools bring. Without a CMake
rem         that is new enough it says what to install.
rem Writes: nothing itself. PATH stays as it is outside this file.
rem Undo:   nothing to undo. `scfa path` makes it `scfa` in every folder, `path --remove` takes that back.
rem macOS and Linux have scfa beside this file.
rem
rem GUARDED(behaviour): it finds CMake and hands on, as the file scfa does for macOS and Linux, and stands in the root.
rem   Why: what it knew about a command would hold on Windows only, and no test of the commands would see it.
rem   Guard: tests/launch/EntryRules.cpp, and .github/workflows/command.yml types it in cmd, PowerShell and Git Bash.
rem   To change it: docs/rules/one-command-does-each-task.md
setlocal DisableDelayedExpansion

rem ---- CMake and Ninja ----
rem What was typed, for the hints of the commands.
rem PowerShell gives the whole path of the file for `./scfa`.
if not defined SCFA_COMMAND if /i "%~0"=="%~f0" if /i "%CD%\"=="%~dp0" set "SCFA_COMMAND=./scfa"
if not defined SCFA_COMMAND set "SCFA_COMMAND=%~0"
set "scfa_script=%~dp0cmake\launch\scfa.cmake"
rem CMake reads a ; as the end of a name, and would then seem to be missing or too old.
if not "%scfa_script:;=%"=="%scfa_script%" (
  echo CMake cannot build in a folder whose name has a semicolon: "%~dp0">&2
  set "scfa_status=1"
  goto end
)
set "scfa_cmake="
set "scfa_ninja="
for %%F in (cmake.exe) do set "scfa_cmake=%%~$PATH:F"
for %%F in (ninja.exe) do set "scfa_ninja=%%~$PATH:F"

rem The script itself says which CMake is new enough: an older one stops at its first line.
set "scfa_good="
if defined scfa_cmake "%scfa_cmake%" -P "%scfa_script%" -- help >nul 2>nul && set "scfa_good=1"
if defined scfa_good if defined scfa_ninja goto run

rem By its name, through PATH: `for /f` would lose the quotes around a folder with parentheses.
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
set "scfa_visual="
for /f "usebackq delims=" %%F in (`vswhere.exe -latest -products * -property installationPath 2^>nul`) do set "scfa_visual=%%F\Common7\IDE\CommonExtensions\Microsoft\CMake"
if not defined scfa_ninja if exist "%scfa_visual%\Ninja\ninja.exe" set "PATH=%scfa_visual%\Ninja;%PATH%"
if defined scfa_good goto run
if not exist "%scfa_visual%\CMake\bin\cmake.exe" goto missing
set "scfa_cmake=%scfa_visual%\CMake\bin\cmake.exe"
rem The steps of a command start cmake and ctest by their names too.
set "PATH=%scfa_visual%\CMake\bin;%PATH%"
"%scfa_cmake%" -P "%scfa_script%" -- help >nul 2>nul && goto run

:missing
if defined scfa_cmake "%scfa_cmake%" -P "%scfa_script%" -- help >nul
if defined scfa_cmake echo The CMake that says so: %scfa_cmake%>&2
if not defined scfa_cmake echo CMake is not installed.>&2
echo Install it, open a new terminal and try again. Either:>&2
echo   winget install --exact --id Kitware.CMake>&2
echo   winget install --exact --id Ninja-build.Ninja>&2
echo or add "C++ CMake tools for Windows" in the Visual Studio Installer, which holds both.>&2
set "scfa_status=1"
goto end

rem ---- The command ----
:run
rem Without a console a script or an agent reads the output, which is short then (--quiet), and nobody can press a key.
if defined SCFA_OUTPUT if not defined SCFA_DOUBLE_CLICK goto start
powershell -NoProfile -NonInteractive -InputFormat None -Command "exit ([int][Console]::IsOutputRedirected + 2 * [int][Console]::IsInputRedirected)"
set "scfa_console=%ERRORLEVEL%"
if "%scfa_console%"=="2" set "SCFA_DOUBLE_CLICK="
if "%scfa_console%"=="3" set "SCFA_DOUBLE_CLICK="
if defined SCFA_OUTPUT goto start
if "%scfa_console%"=="1" set "SCFA_OUTPUT=quiet"
if "%scfa_console%"=="3" set "SCFA_OUTPUT=quiet"
:start
rem `update` may replace this file, and cmd reads the next line only when a command has ended: all that comes after
rem `update` stands in its own line. The other commands need no such line, where an odd quote would take the rest with it.
for %%W in ("%~1" "%~2" "%~3" "%~4" "%~5" "%~6" "%~7" "%~8" "%~9") do if /i "%%~W"=="update" goto update
"%scfa_cmake%" -P "%scfa_script%" -- %*
set "scfa_status=%ERRORLEVEL%"

:end
if not defined SCFA_DOUBLE_CLICK exit /b %scfa_status%
echo.
if "%scfa_status%"=="0" (echo Done: %1.) else echo Failed: %1, status %scfa_status%. The reason is above.
echo Press a key to close.
pause >nul
exit /b %scfa_status%

:update
rem Kept before !names! have a meaning, or an argument would lose its !.
set scfa_words=%*
setlocal EnableDelayedExpansion
"!scfa_cmake!" -P "!scfa_script!" -- !scfa_words! & set "scfa_status=!ERRORLEVEL!" & (if defined SCFA_DOUBLE_CLICK (echo.& (if "!scfa_status!"=="0" (echo Done: update.) else echo Failed: update, status !scfa_status!. The reason is above.) & echo Press a key to close.& pause >nul)) & exit /b !scfa_status!
