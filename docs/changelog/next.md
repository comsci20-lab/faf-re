<!-- Made by tools/docs/changelog.py from data/next.json: change that file, then run `changelog.py render`. -->

# scfa-re: not released yet

On master, in no release yet. Last change 2027-01-01 · up to [`22f1577`](https://github.com/Draiget/scfa-re/commit/22f15770aa8c2b387aaaf37415205404cf461467) · changes since [2026.12.007](2026.12.007.md) · [every commit](https://github.com/Draiget/scfa-re/compare/2026.12.007...master)

<img src="badges/new.svg" alt="New" height="18" align="absmiddle"> 3 &nbsp; <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> 6 &nbsp; <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> 18

## Speed

- <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> Large battles run a little faster. <a href="https://github.com/Draiget/scfa-re/commit/bc8bab472" title="Commit bc8bab4"><img src="badges/commit.svg" alt="commit bc8bab4" height="14" align="absmiddle"></a>
- <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> Games with AI players that use many scripts simulate a little faster. <a href="https://github.com/Draiget/scfa-re/commit/dfdbc6bbf" title="Commit dfdbc6b"><img src="badges/commit.svg" alt="commit dfdbc6b" height="14" align="absmiddle"></a>
- <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> Giving a patrol order to a large group of units no longer causes a long pause. <a href="https://github.com/Draiget/scfa-re/commit/26a6f1764" title="Commit 26a6f17"><img src="badges/commit.svg" alt="commit 26a6f17" height="14" align="absmiddle"></a>
- <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> On a Linux server or PC with every core busy, the short pause a few times a minute that came with cleaning up script memory is smaller. <a href="https://github.com/Draiget/scfa-re/commit/72d3c7c1c" title="Commit 72d3c7c"><img src="badges/commit.svg" alt="commit 72d3c7c" height="14" align="absmiddle"></a>
- <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> Fights with much smoke and fire run a little faster where the graphics card is the limit. <a href="https://github.com/Draiget/scfa-re/commit/3cfb61a13" title="Commit 3cfb61a"><img src="badges/commit.svg" alt="commit 3cfb61a" height="14" align="absmiddle"></a>
- <img src="badges/faster.svg" alt="Faster" height="18" align="absmiddle"> Giving an order to a very large group of units causes a shorter pause. <a href="https://github.com/Draiget/scfa-re/commit/ec56a7780" title="Commit ec56a77"><img src="badges/commit.svg" alt="commit ec56a77" height="14" align="absmiddle"></a>

## Interface

- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> The launcher's music plays on through the background battle, Skirmish and the lobbies, dialogs match the chosen theme, and closing a lobby returns to the launcher. [#1421](https://github.com/Draiget/scfa-re/pull/1421) <a href="https://github.com/Draiget/scfa-re/commit/7934a3281" title="Commit 7934a32"><img src="badges/commit.svg" alt="commit 7934a32" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> Loss, resends and Reconnect are always those of the right player, also when the lobby had to change a name. <a href="https://github.com/Draiget/scfa-re/commit/81fa900d9" title="Commit 81fa900"><img src="badges/commit.svg" alt="commit 81fa900" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> The battle behind the menu no longer shows chat lines of its computer players. <a href="https://github.com/Draiget/scfa-re/commit/c94e39dcb" title="Commit c94e39d"><img src="badges/commit.svg" alt="commit c94e39d" height="14" align="absmiddle"></a>

## Launcher

- <img src="badges/new.svg" alt="New" height="18" align="absmiddle"> A room on our servers opens its lobby at once, and the launch takes everyone from it straight into the game. <a href="https://github.com/Draiget/scfa-re/commit/8b3724600" title="Commit 8b37246"><img src="badges/commit.svg" alt="commit 8b37246" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> The menu background movie plays again when the background battle is turned off and while game files are being checked or downloaded. [#1482](https://github.com/Draiget/scfa-re/pull/1482) <a href="https://github.com/Draiget/scfa-re/commit/a7039d5b7" title="Commit a7039d5"><img src="badges/commit.svg" alt="commit a7039d5" height="14" align="absmiddle"></a>

## Replays

- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> Save Replay keeps your last match when you leave the next game while its map still loads. <a href="https://github.com/Draiget/scfa-re/commit/0ba130d22" title="Commit 0ba130d"><img src="badges/commit.svg" alt="commit 0ba130d" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> Replays that are saved at the same moment no longer overwrite each other. <a href="https://github.com/Draiget/scfa-re/commit/18746aa65" title="Commit 18746aa"><img src="badges/commit.svg" alt="commit 18746aa" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> A replay opened while the computer's speed test runs plays with its own game version. <a href="https://github.com/Draiget/scfa-re/commit/83f1a9659" title="Commit 83f1a96"><img src="badges/commit.svg" alt="commit 83f1a96" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> A replay or save interrupted while it gets its name no longer leaves an empty file in the list. <a href="https://github.com/Draiget/scfa-re/commit/051b21d68" title="Commit 051b21d"><img src="badges/commit.svg" alt="commit 051b21d" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> A saved multiplayer game loads correctly after a replay whose map was missing. <a href="https://github.com/Draiget/scfa-re/commit/04d269eb7" title="Commit 04d269e"><img src="badges/commit.svg" alt="commit 04d269e" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> A full disk no longer stops a match; the match goes on without its replay. <a href="https://github.com/Draiget/scfa-re/commit/9032f0a23" title="Commit 9032f0a"><img src="badges/commit.svg" alt="commit 9032f0a" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> Restart Session records a replay again after a match whose replay file couldn't be written. <a href="https://github.com/Draiget/scfa-re/commit/58cf4fc8b" title="Commit 58cf4fc"><img src="badges/commit.svg" alt="commit 58cf4fc" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> Save Replay can no longer save another game's replay under the name of the match you played. <a href="https://github.com/Draiget/scfa-re/commit/c585befdb" title="Commit c585bef"><img src="badges/commit.svg" alt="commit c585bef" height="14" align="absmiddle"></a>

## Graphics

- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> With two monitors on Vulkan, the second picture no longer freezes after changes of the resolution. <a href="https://github.com/Draiget/scfa-re/commit/4e480955e" title="Commit 4e48095"><img src="badges/commit.svg" alt="commit 4e48095" height="14" align="absmiddle"></a>

## Network

- <img src="badges/new.svg" alt="New" height="18" align="absmiddle"> A room's lobby can run on one server and its game on another; the game moves you there by itself. <a href="https://github.com/Draiget/scfa-re/commit/f41bba00b" title="Commit f41bba0"><img src="badges/commit.svg" alt="commit f41bba0" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> The game sends less needless data, most of all to players of the original game, as packets aren't sent again too soon. <a href="https://github.com/Draiget/scfa-re/commit/8386d101b" title="Commit 8386d10"><img src="badges/commit.svg" alt="commit 8386d10" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> The ping to a game server is shown as unknown until it is measured, not as 100 ms. <a href="https://github.com/Draiget/scfa-re/commit/ba9e311dc" title="Commit ba9e311"><img src="badges/commit.svg" alt="commit ba9e311" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> When a player can't join a room, the game's log now says which network messages were lost and why. <a href="https://github.com/Draiget/scfa-re/commit/ed4c05c60" title="Commit ed4c05c"><img src="badges/commit.svg" alt="commit ed4c05c" height="14" align="absmiddle"></a>
- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> A hosted game's server can no longer keep running unseen after the game has crashed. <a href="https://github.com/Draiget/scfa-re/commit/22f15770a" title="Commit 22f1577"><img src="badges/commit.svg" alt="commit 22f1577" height="14" align="absmiddle"></a>

## Lua API and mods

- <img src="badges/new.svg" alt="New" height="18" align="absmiddle"> **2 new Lua functions** for mods and interface scripts: `ScfaAudio_KeepLauncherMusicOnExit`, `ScfaAudio_SetLauncherMusic`. [What each one does](https://github.com/Draiget/scfa-re/blob/master/docs/reference/lua-added.md).

## Other changes

- <img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle"> When the game ends because the computer has no memory left, its crash report is complete. <a href="https://github.com/Draiget/scfa-re/commit/0ac660d89" title="Commit 0ac660d"><img src="badges/commit.svg" alt="commit 0ac660d" height="14" align="absmiddle"></a>

[All versions](README.md)
