<!-- Made by tools/docs/changelog.py from data/next.json: change that file, then run `changelog.py render`. -->

# scfa-re: not released yet

On master, in no release yet. Last change 2026-12-26 · up to [`f9b5109`](https://github.com/Draiget/scfa-re/commit/f9b5109c167b6e2dca1d9ff4e5395742c0235d5a) · changes since [2026.12.005](2026.12.005.md) · [every commit](https://github.com/Draiget/scfa-re/compare/2026.12.005...master)

<img src="badges/new.svg" alt="New" height="18" align="absmiddle"> 5 &nbsp; <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> 3 &nbsp; <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> 6

## Speed

- <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> With the network graph open, the windows around it cost the graphics card less to draw. <a href="https://github.com/Draiget/scfa-re/commit/11ca65f4d" title="Commit 11ca65f"><img src="badges/commit.svg" alt="commit 11ca65f" height="14" align="absmiddle"></a>
- <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> With hundreds of maps or mods the menu no longer stops for seconds the first time it lists them after a start of the PC. [#1152](https://github.com/Draiget/scfa-re/pull/1152) <a href="https://github.com/Draiget/scfa-re/commit/e57af1140" title="Commit e57af11"><img src="badges/commit.svg" alt="commit e57af11" height="14" align="absmiddle"></a>
- <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> On Windows the interface now rarely freezes for a few milliseconds while it checks which keys are held down. <a href="https://github.com/Draiget/scfa-re/commit/8767d31c3" title="Commit 8767d31"><img src="badges/commit.svg" alt="commit 8767d31" height="14" align="absmiddle"></a>

## Interface

- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> The lobby's sim speed estimate is closer to how recorded games really ran, and more of its slowdown warnings are right. <a href="https://github.com/Draiget/scfa-re/commit/ab4a08cf8" title="Commit ab4a08c"><img src="badges/commit.svg" alt="commit ab4a08c" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> Measuring your PC's sim speed in the lobby takes about a minute at most, and it is repeated when another program was busy meanwhile. <a href="https://github.com/Draiget/scfa-re/commit/964b4ab55" title="Commit 964b4ab"><img src="badges/commit.svg" alt="commit 964b4ab" height="14" align="absmiddle"></a>

## Launcher

- <img src="badges/new.svg" alt="New" height="18" align="absmiddle"> The launcher has a "Report a bug" button that sends your description with the logs and the last crash, no account needed; after a crash it offers to send the report. <a href="https://github.com/Draiget/scfa-re/commit/fc0f51dcf" title="Commit fc0f51d"><img src="badges/commit.svg" alt="commit fc0f51d" height="14" align="absmiddle"></a>

## Replays

- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> Opening a live game shown with a delay no longer freezes; a screen says it waits and starts by itself. <a href="https://github.com/Draiget/scfa-re/commit/43c05a3cf" title="Commit 43c05a3"><img src="badges/commit.svg" alt="commit 43c05a3" height="14" align="absmiddle"></a>

## Graphics

- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> Far hills no longer show dark triangles when Ground depth is on. <a href="https://github.com/Draiget/scfa-re/commit/99b189b62" title="Commit 99b189b"><img src="badges/commit.svg" alt="commit 99b189b" height="14" align="absmiddle"></a>

## Network

- <img src="badges/new.svg" alt="New" height="18" align="absmiddle"> Server lobbies have a new option, Spectator Delay: spectators watch 10 minutes behind unless changed. <a href="https://github.com/Draiget/scfa-re/commit/650bb4938" title="Commit 650bb49"><img src="badges/commit.svg" alt="commit 650bb49" height="14" align="absmiddle"></a>

## Crash and desync reports

- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> The game no longer crashes when it sends a report while its log folder holds a file with an unusual name. <a href="https://github.com/Draiget/scfa-re/commit/2f7470d39" title="Commit 2f7470d"><img src="badges/commit.svg" alt="commit 2f7470d" height="14" align="absmiddle"></a>

## Lua API and mods

- <img src="badges/new.svg" alt="New" height="18" align="absmiddle"> **4 new Lua functions** for mods and interface scripts: `CMauiControl:SetDrawApart`, `FafLibrary_BugReportInfo`, `FafLibrary_SendBugReport`, `FafLibrary_ShowBugReports`. [What each one does](https://github.com/Draiget/scfa-re/blob/master/docs/reference/lua-added.md).
- <img src="badges/new.svg" alt="New" height="18" align="absmiddle"> New console variable `wnd_SwitchDisplayMode` (default 0) lets full screen switch the display to the chosen resolution, as before. [#1154](https://github.com/Draiget/scfa-re/pull/1154) <a href="https://github.com/Draiget/scfa-re/commit/dbc10cc9a" title="Commit dbc10cc"><img src="badges/commit.svg" alt="commit dbc10cc" height="14" align="absmiddle"></a>

## Other changes

- <img src="badges/new.svg" alt="New" height="18" align="absmiddle"> Full screen at a lower resolution no longer switches the monitor on Direct3D 11, 12 and Vulkan: the game enlarges its picture itself, with a filter that keeps text sharper than plain smoothing, and Alt+Tab no longer changes the monitor's mode. [#1154](https://github.com/Draiget/scfa-re/pull/1154) <a href="https://github.com/Draiget/scfa-re/commit/dbc10cc9a" title="Commit dbc10cc"><img src="badges/commit.svg" alt="commit dbc10cc" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> On Linux, a crash that damaged the game's memory now leaves a crash report. <a href="https://github.com/Draiget/scfa-re/commit/f9b5109c1" title="Commit f9b5109"><img src="badges/commit.svg" alt="commit f9b5109" height="14" align="absmiddle"></a>

[All versions](README.md)
