// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// The launcher's update notice (data/scfa/modules/lua/ui/launcher/updates.lua) without the launcher: which
// releases a build is offered, and whether it installs them by itself or only shows the download page (issue #525).

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLauncherUpdates : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      std::ifstream in(SCFA_LAUNCHER_UPDATES_LUA, std::ios::binary);
      ASSERT_TRUE(in.good()) << SCFA_LAUNCHER_UPDATES_LUA;
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      // What the file imports and calls, and the engine's side of updates as a test sets it.
      Run(R"(
        option = true
        function LOG() end
        function WARN() end
        function HasCommandLineArg() return false end
        function GetSystemTimeSeconds() return 0 end
        profile = {}
        function import(path)
          if path == '/lua/user/prefs.lua' then
            return { GetOption = function() return option end,
                     GetFromCurrentProfile = function(key) return profile[key] end,
                     SetToCurrentProfile = function(key, value) profile[key] = value end }
          elseif path == '/lua/version.lua' then
            return { GetVersion = function() return '3840' end }
          elseif path == '/scfa/modules/lua/ui/launcher/battle.lua' then
            return battle
          end
          return {}
        end
        inBattle = false
        left = {}
        battle = { Leave = function(method, args)
          if inBattle then table.insert(left, method) return true end
          return false
        end }
        function GetEngineInfo() return { Version = running } end
        system = { canInstall = true, why = '' }
        function ScfaUpdate_System() return system end
        started = {}
        function ScfaUpdate_Start(release) table.insert(started, release.tag_name) return true end
        state = { state = 'idle', key = '' }
        function ScfaUpdate_State() return state end
        installs = {}
        function ScfaUpdate_Install(restart) table.insert(installs, restart) return installOk ~= false, 'no setup' end
        notes = {}
        launcher = { notify = { Add = function(self, kind, title) table.insert(notes, title) end } }
        function Signed(tag)
          return { tag_name = tag, assets = { { name = 'release.json' }, { name = 'release.json.sig' } } }
        end
        function NewerTags(version, tags)
          local list = {}
          for _, tag in tags do
            table.insert(list, { tag_name = tag })
          end
          local out = ''
          for _, release in Newer(list, version) do
            out = out .. release.tag_name .. ' '
          end
          return out
        end)");
      Run(source);
    }
  };

  TEST_F(
    LuaLauncherUpdates,
    AReleaseBuildIsOfferedNewerReleasesOnly
  )
  {
    const std::string tags =
      "{'2026.11.015', '2026.11.017', '2026.12.001', '2026.11.018-nightly', '2026.11.016', 'v1.1.2'}";
    EXPECT_EQ(Str("return NewerTags('2026.11.016', " + tags + ")"), "2026.12.001 2026.11.017 ");
    EXPECT_EQ(Str("return NewerTags('2026.12.001', " + tags + ")"), "");
  }

  TEST_F(
    LuaLauncherUpdates,
    ANightlyTakesNightliesAndTheReleaseOfItsNumber
  )
  {
    EXPECT_EQ(
      Str("return NewerTags('2026.11.016-nightly', {'2026.11.016', '2026.11.017-nightly', '2026.11.015'})"),
      "2026.11.017-nightly 2026.11.016 "
    );
  }

  // 2026.11.016's players are told about 017 although their build can't install it.
  TEST_F(
    LuaLauncherUpdates,
    ADirtyBuildIsStillOfferedNewerReleases
  )
  {
    EXPECT_EQ(Str("return NewerTags('2026.11.016-51b37d2-dirty', {'2026.11.016', '2026.11.017'})"), "2026.11.017 ");
    EXPECT_EQ(Str("return NewerTags('51b37d2-dirty', {'2026.11.017'})"), "");
    EXPECT_EQ(Str("return NewerTags('', {'2026.11.017'})"), "");
  }

  TEST_F(
    LuaLauncherUpdates,
    DraftsAndPreReleasesAreLeftOut
  )
  {
    EXPECT_EQ(
      Num(R"(return table.getn(Newer({{ tag_name = '2026.11.017', draft = true },
                                      { tag_name = '2026.11.018', prerelease = true }}, '2026.11.016')))"),
      0.0
    );
    EXPECT_EQ(Num("return table.getn(Newer(nil, '2026.11.016'))"), 0.0);
  }

  TEST_F(
    LuaLauncherUpdates,
    ASignedReleaseDownloadsAndInstallsWhenTheGameCloses
  )
  {
    Run(R"(
      running = '2026.11.016'
      updates = Create(launcher)
      updates:Offer(Signed('2026.11.017'))
      updates:Offer(Signed('2026.11.017')))");
    EXPECT_EQ(Str("return started[1]"), "2026.11.017");
    EXPECT_EQ(Str("return notes[1]"), "Downloading 2026.11.017");
    Run("state = { state = 'ready', key = '2026.11.017' } updates:PollStaging() updates:PollStaging()");
    EXPECT_EQ(Num("return table.getn(installs)"), 1.0); // set up once, whatever the polls
    EXPECT_FALSE(Bool("return installs[1]"));
    EXPECT_EQ(Str("return notes[table.getn(notes)]"), "2026.11.017 is ready");
  }

  TEST_F(
    LuaLauncherUpdates,
    ABuildThatCannotInstallGetsTheDownloadPageAndWhy
  )
  {
    Run(R"(
      running = '2026.11.016-51b37d2-dirty'
      system = { canInstall = false, why = 'this is a development build' }
      updates = Create(launcher)
      updates:Offer(Signed('2026.11.017'))
      updates:Offer(Signed('2026.11.017')))");
    EXPECT_EQ(Num("return table.getn(started)"), 0.0);
    EXPECT_EQ(Num("return table.getn(notes)"), 1.0); // told once
    EXPECT_EQ(Str("return notes[1]"), "Update available: 2026.11.017");
    EXPECT_EQ(Str("return updates.autoWhy"), "This build can't update itself: this is a development build.");
  }

  TEST_F(
    LuaLauncherUpdates,
    UnsignedReleasesAndTheOptionOffInstallNothing
  )
  {
    Run(R"(
      running = '2026.11.016'
      updates = Create(launcher)
      updates:Offer({ tag_name = '2026.11.017', assets = { { name = 'release.json' } } }))");
    EXPECT_EQ(Num("return table.getn(started)"), 0.0);
    Run("option = false updates:Offer(Signed('2026.11.018'))");
    EXPECT_EQ(Num("return table.getn(started)"), 0.0);
    EXPECT_EQ(Str("return updates.autoWhy"), "Automatic updates are off (Options).");
  }

  TEST_F(
    LuaLauncherUpdates,
    AFailedDownloadOrSetupIsSaidOnce
  )
  {
    Run(R"(
      running = '2026.11.016'
      updates = Create(launcher)
      updates:Offer(Signed('2026.11.017'))
      state = { state = 'failed', key = '2026.11.017', message = 'broke off' }
      updates:PollStaging()
      updates:PollStaging())");
    EXPECT_EQ(Num("return table.getn(notes)"), 2.0);
    EXPECT_EQ(Str("return notes[2]"), "Update not downloaded");
    Run(R"(
      installOk = false
      state = { state = 'ready', key = '2026.11.017' }
      updates:PollStaging()
      updates:PollStaging())");
    EXPECT_EQ(Num("return table.getn(installs)"), 1.0);
    EXPECT_EQ(Str("return notes[3]"), "Update not installed");
    // The same release again an hour later fails again: not said again.
    Run(R"(
      installOk = nil
      state = { state = 'failed', key = '2026.11.017', message = 'broke off' }
      updates:Offer(Signed('2026.11.017'))
      updates:PollStaging())");
    EXPECT_EQ(Num("return table.getn(notes)"), 4.0); // "Downloading" once more, no second failure
    // The next release starts over.
    Run(R"(
      state = { state = 'idle', key = '' }
      updates:Offer(Signed('2026.11.018'))
      state = { state = 'failed', key = '2026.11.018', message = 'broke off' }
      updates:PollStaging()
      updates:PollStaging())");
    EXPECT_EQ(Num("return table.getn(notes)"), 6.0);
    EXPECT_EQ(Str("return notes[6]"), "Update not downloaded");
  }

  // A download that gave up waiting for the connection keeps what came: the release list is read again in five
  // minutes, not the hour, and the download goes on. A download that failed otherwise (a checksum) waits the hour.
  TEST_F(
    LuaLauncherUpdates,
    ADownloadThatGaveUpOnTheConnectionGoesOnSoon
  )
  {
    Run(R"(
      running = '2026.11.016'
      updates = Create(launcher)
      updates:Offer(Signed('2026.11.017'))
      updates.nextCheck = 3600
      state = { state = 'failed', key = '2026.11.017', message = 'checksum: scfa-engine.zip didn\'t match its checksum' }
      updates:PollStaging())");
    EXPECT_EQ(Num("return updates.nextCheck"), 3600.0);
    Run(R"(
      state = { state = 'failed', key = '2026.11.017',
                message = 'x.zip: no answer (gave up after 8 tries; what came is kept)' }
      updates:PollStaging())");
    EXPECT_EQ(Num("return updates.nextCheck"), 300.0);
  }

  // ScfaUpdate_Start refuses a second release once setup waits to install the first.
  TEST_F(
    LuaLauncherUpdates,
    ALaterReleaseWaitsForTheOneSetupInstalls
  )
  {
    Run(R"(
      running = '2026.11.016'
      updates = Create(launcher)
      updates:Offer(Signed('2026.11.017'))
      state = { state = 'ready', key = '2026.11.017' }
      updates:PollStaging()
      function ScfaUpdate_Start() return false end
      updates:Offer(Signed('2026.11.018'))
      updates:PollStaging())");
    EXPECT_EQ(Str("return updates.staging"), "2026.11.017");
    EXPECT_EQ(Str("return updates.armed"), "exit");
    EXPECT_EQ(Num("return table.getn(installs)"), 1.0);
    EXPECT_EQ(Str("return notes[table.getn(notes)]"), "2026.11.017 is ready");
    // The launcher made again after a match.
    Run("updates = Create(launcher) updates:Offer(Signed('2026.11.018')) updates:PollStaging()");
    EXPECT_EQ(Str("return updates.staging"), "2026.11.017");
  }

  // FAF's GetVersion writes a log line on every call, and the launcher's status bar asks for the version on every
  // refresh (twice a second): the launcher reads it through GetVersionData, which writes nothing.
  TEST_F(
    LuaLauncherUpdates,
    TheGameVersionIsReadWithoutALogLine
  )
  {
    Run(R"(
      logged = 0
      versionModule = { GetVersion = function() logged = logged + 1 return '3841' end,
                        GetVersionData = function() return '3841', 'FAF', 'f643861' end }
      local plainImport = import
      function import(path)
        if path == '/lua/version.lua' then return versionModule end
        return plainImport(path)
      end
      for i = 1, 10 do FafGameVersion() FafGameVersionText() end)");
    EXPECT_EQ(Num("return logged"), 0.0);
    EXPECT_EQ(Num("return FafGameVersion()"), 3841.0);
    EXPECT_EQ(Str("return FafGameVersionText()"), "3841");
    // FAF's files from before GetVersionData still give the version.
    Run("versionModule.GetVersionData = nil");
    EXPECT_EQ(Num("return FafGameVersion()"), 3841.0);
    // Game files without version.lua: nil, and no import that would warn on every refresh.
    Run(R"(
      imported = 0
      function DiskGetFileInfo() return false end
      versionModule.GetVersion = function() imported = imported + 1 return '1' end)");
    EXPECT_TRUE(Bool("return FafGameVersionText() == nil and FafGameVersion() == nil"));
    EXPECT_EQ(Num("return imported"), 0.0);
  }

  TEST_F(
    LuaLauncherUpdates,
    ReportsReplayCoverageOnceForTheInstalledVersion
  )
  {
    Run(R"(
      profile.scfa_version_note = '3841 test'
      function FafGameVersion() return 3841 end
      function GetEngineInfo()
        return { Version = 'test', LatestGameVersion = 3841, TestedGameVersions = {3835, 3840, 3841} }
      end
      Create(launcher)
      Create(launcher))");
    EXPECT_EQ(Num("return table.getn(notes)"), 1.0);
    EXPECT_EQ(Str("return notes[1]"), "FAF 3841 compatibility OK");
    EXPECT_EQ(Str("return profile.scfa_version_note"), "3841 test tested");
  }

  TEST_F(
    LuaLauncherUpdates,
    SupportWithoutReplayCoverageStillWarns
  )
  {
    Run(R"(
      function FafGameVersion() return 3841 end
      function GetEngineInfo()
        return { Version = 'test', LatestGameVersion = 3841, TestedGameVersions = {3835, 3840} }
      end
      Create(launcher))");
    EXPECT_EQ(Str("return notes[1]"), "Game version 3841 not tested");
    EXPECT_TRUE(Bool("return string.find(VersionNote(GetEngineInfo(), 3842), 'newer than') ~= nil"));
    EXPECT_TRUE(Bool("return VersionNote({}, 3841) == nil and VersionNote(GetEngineInfo(), nil) == nil"));
  }

  // FAF's game files (updates.lua PollGameFiles): checked once signed in; staged ones are offered as a restart, and
  // a start whose apply was refused doesn't send the player round again.
  class LuaLauncherGameFiles : public LuaLauncherUpdates
  {
  protected:
    void SetUp() override
    {
      LuaLauncherUpdates::SetUp();
      Run(
        R"(
        status = { signIn = 'signedin', loadedMod = 'faf' }
        function FafOnline_Status() return status end
        queues = { state = 'idle' }
        function FafOnline_Queues() return queues end
        checks = 0
        function FafGameFiles_Update() checks = checks + 1 files = { state = 'working' } return true, '' end
        files = { state = 'idle' }
        function FafGameFiles_UpdateState() return files end
        applies = 0
        applyOk, applyWhy = true, ''
        function FafGameFiles_ApplyNow()
          applies = applies + 1
          if applyOk then files = { state = 'ready', result = 'current 3842' } end
          return applyOk, applyWhy
        end
        rebuilds = 0
        function EngineStartFrontEndUI() rebuilds = rebuilds + 1 end
        frontEnd = {}
        function GetFrontEndData(key) return frontEnd[key] end
        function SetFrontEndData(key, value) frontEnd[key] = value end
        now = 0
        function GetSystemTimeSeconds() return now end
        forked = {}
        function ForkThread(fn) table.insert(forked, fn) end
        function WaitSeconds() end
        function RunForked() local list = forked forked = {} for _, fn in list do fn() end end
        busy = false
        function launcher:Busy() return busy end
        restarts = {}
        function launcher:RestartOn(mod, action) table.insert(restarts, mod .. ' ' .. action.kind) return true end
        updates = Create(launcher)
        -- The check runs, and FAF's 3842 is staged.
        function Staged() updates:PollGameFiles() files = { state = 'ready', result = 'staged 3842' } updates:PollGameFiles() end)"
      );
    }
  };

  TEST_F(
    LuaLauncherGameFiles,
    NoCheckBeforeSignIn
  )
  {
    Run("status.signIn = 'signedout' updates:PollGameFiles() updates:PollGameFiles()");
    EXPECT_EQ(Num("return checks"), 0.0);
    Run("status.signIn = 'signedin' updates:PollGameFiles() updates:PollGameFiles()");
    EXPECT_EQ(Num("return checks"), 1.0); // one check runs; polls follow it
  }

  TEST_F(
    LuaLauncherGameFiles,
    StagedFilesGoIntoPlaceWithoutARestart
  )
  {
    Run("Staged()");
    EXPECT_EQ(Num("return updates.stagedGameVersion"), 3842.0);
    Run("updates:PollGameFiles() RunForked()");
    EXPECT_EQ(Num("return applies"), 1.0);
    EXPECT_EQ(Num("return rebuilds"), 1.0); // the front end is built again on the new files
    EXPECT_EQ(Num("return table.getn(restarts)"), 0.0);
    EXPECT_EQ(Num("return frontEnd.scfa_gamefiles_applied.version"), 3842.0);
    // The launcher built again: it says the version is in, once, and finds the files current (no second apply).
    Run("updates = Create(launcher) updates:PollGameFiles() updates:PollGameFiles() updates:PollGameFiles()");
    EXPECT_EQ(Str("return notes[table.getn(notes)]"), "FAF game version 3842 installed");
    EXPECT_EQ(Num("return applies"), 1.0);
    EXPECT_TRUE(Bool("return frontEnd.scfa_gamefiles_applied == false"));
    EXPECT_TRUE(Bool("return updates.stagedGameVersion == nil"));
  }

  TEST_F(
    LuaLauncherGameFiles,
    NothingIsTakenFromThePlayer
  )
  {
    // A dialog open, a match being made, a search: the update waits, and goes in once none of them is there.
    Run("Staged() busy = true updates:PollGameFiles()");
    Run("busy = false status.match = 'preparing' updates:PollGameFiles()");
    Run("status.match = nil queues.state = 'searching' updates:PollGameFiles()");
    EXPECT_EQ(Num("return applies"), 0.0);
    Run("queues.state = 'idle' updates:PollGameFiles()");
    EXPECT_EQ(Num("return applies"), 1.0);
  }

  TEST_F(
    LuaLauncherGameFiles,
    TheBattleEndsFirst
  )
  {
    Run("Staged() inBattle = true updates:PollGameFiles() updates:PollGameFiles()");
    EXPECT_EQ(Str("return left[1]"), "ApplyGameFiles");
    EXPECT_EQ(Num("return table.getn(left)"), 1.0); // asked once
    EXPECT_EQ(Num("return applies"), 0.0);
  }

  TEST_F(
    LuaLauncherGameFiles,
    AnApplyWithNothingStagedSaysNothing
  )
  {
    // The battle's pending apply comes after an earlier launcher put the files in place (a new check runs): no
    // warning, no apply, and what waited goes on.
    Run(R"(
      function launcher:HostRequest(request) hosted = request.title end
      files = { state = 'working' }
      applied, why = updates:ApplyGameFiles({ method = 'HostRequest', args = { { title = 'y' } } })
      RunForked())");
    EXPECT_TRUE(Bool("return applied"));
    EXPECT_EQ(Str("return why"), "nothing staged");
    EXPECT_EQ(Num("return applies"), 0.0);
    EXPECT_EQ(Num("return table.getn(notes)"), 0.0);
    EXPECT_EQ(Str("return hosted"), "y");
  }

  TEST_F(
    LuaLauncherGameFiles,
    AFileInUseIsTriedAgainLater
  )
  {
    Run("Staged() applyOk, applyWhy = false, 'lua.nx2 is in use' updates:PollGameFiles() updates:PollGameFiles()");
    EXPECT_EQ(Num("return applies"), 1.0); // not again at once
    EXPECT_EQ(Str("return notes[table.getn(notes)]"), "FAF game version 3842 not installed yet");
    EXPECT_EQ(Num("return rebuilds"), 0.0);
    Run("now = 31 applyOk = true updates:PollGameFiles() RunForked()");
    EXPECT_EQ(Num("return applies"), 2.0);
    EXPECT_EQ(Num("return rebuilds"), 1.0);
  }

  TEST_F(
    LuaLauncherGameFiles,
    AGameWaitsUntilTheFilesAreIn
  )
  {
    // Hosting, joining and searching with a version staged: the files go in first, and the host request runs on the
    // front end built on them.
    Run("busy = true Staged() busy = false");
    EXPECT_EQ(Num("return applies"), 0.0);
    Run(R"(go = updates:BeforeMatch({ method = 'HostRequest', args = { { title = 'w' } } }) RunForked())");
    EXPECT_EQ(Str("return go"), "later");
    EXPECT_EQ(Num("return applies"), 1.0);
    EXPECT_EQ(Num("return rebuilds"), 1.0);
    EXPECT_EQ(Str("return frontEnd.scfa_gamefiles_applied.after.method"), "HostRequest");
  }

  TEST_F(
    LuaLauncherGameFiles,
    NoGameOnTheOldFilesWhileOneIsInUse
  )
  {
    // A file in use keeps the old version in place: hosting or joining on it would play another game version than
    // the other players, so the player is told why instead.
    Run(R"(
      function launcher:HostRequest(request) hosted = request.title end
      applyOk, applyWhy = false, 'lua.nx2 is in use'
      Staged()
      go, why = updates:BeforeMatch({ method = 'HostRequest', args = { { title = 'z' } } })
      RunForked())");
    EXPECT_FALSE(Bool("return go ~= nil"));
    EXPECT_TRUE(Bool(
      "return string.find(why, \"3842 is downloaded but can't be installed yet (lua.nx2 is in use)\", 1, "
      "true) ~= nil"
    ));
    EXPECT_FALSE(Bool("return hosted ~= nil"));
    EXPECT_EQ(Num("return rebuilds"), 0.0);
  }

  TEST_F(
    LuaLauncherGameFiles,
    WithNothingStagedTheGameGoesOn
  )
  {
    Run("go = updates:BeforeMatch(nil)");
    EXPECT_EQ(Str("return go"), "go");
    EXPECT_EQ(Num("return applies"), 0.0);
  }

  TEST_F(
    LuaLauncherGameFiles,
    TheActionThatWaitedRunsAfterwards
  )
  {
    // Hosting waited for the update: the front end built on the new files hosts it.
    Run(R"(
      function launcher:HostRequest(request) hosted = request.title end
      frontEnd.scfa_gamefiles_applied = { version = 3842, after = { method = 'HostRequest', args = { { title = 'x' } } } }
      files = { state = 'ready', result = 'current 3842' }
      updates:PollGameFiles()
      RunForked())");
    EXPECT_EQ(Str("return hosted"), "x");
    EXPECT_EQ(Str("return notes[1]"), "FAF game version 3842 installed");
  }

  TEST_F(
    LuaLauncherGameFiles,
    ALauncherBuiltAgainFollowsTheRunningCheck
  )
  {
    // The front end was built again over the battle while a check ran: the new launcher follows it, and applies
    // what it staged, instead of giving up on "a check runs already".
    Run("updates:PollGameFiles() updates = Create(launcher) updates:PollGameFiles()");
    EXPECT_EQ(Num("return checks"), 1.0);
    Run("files = { state = 'ready', result = 'staged 3842' } updates:PollGameFiles()");
    EXPECT_EQ(Num("return updates.stagedGameVersion"), 3842.0);
    Run("updates:PollGameFiles()");
    EXPECT_EQ(Num("return applies"), 1.0);
  }

  TEST_F(
    LuaLauncherGameFiles,
    AFailedCheckGoesAgainSoon
  )
  {
    // The network dropped during the check's download: it runs again in 5 minutes, not an hour.
    Run("updates:PollGameFiles() files = { state = 'failed', message = 'lua.nx2 broke off' } updates:PollGameFiles()");
    Run("now = 299 updates:PollGameFiles()");
    EXPECT_EQ(Num("return checks"), 1.0);
    Run("now = 301 updates:PollGameFiles()");
    EXPECT_EQ(Num("return checks"), 2.0);
  }

  TEST_F(
    LuaLauncherGameFiles,
    CurrentFilesChangeNothing
  )
  {
    Run("updates:PollGameFiles() files = { state = 'ready', result = 'current 3842' } updates:PollGameFiles()");
    EXPECT_TRUE(Bool("return updates.stagedGameVersion == nil"));
    EXPECT_EQ(Num("return table.getn(notes)"), 0.0);
    EXPECT_EQ(Num("return applies"), 0.0);
  }

  TEST_F(
    LuaLauncherGameFiles,
    AStartWithoutFafFilesStopsChecking
  )
  {
    Run(R"(
      function FafGameFiles_Update() checks = checks + 1 return false, "the game runs on a replay's own game files" end
      updates:PollGameFiles()
      updates:PollGameFiles())");
    EXPECT_EQ(Num("return checks"), 1.0);
  }
  // Every launcher file compiles in the game's Lua: one that doesn't takes the whole launcher with it.
  class LuaLauncherFiles : public scfa_lua_tests::LuaFixture
  {};

  TEST_F(
    LuaLauncherFiles,
    EveryLauncherFileCompiles
  )
  {
    int files = 0;
    for (const auto& entry : std::filesystem::directory_iterator(SCFA_LAUNCHER_LUA_DIR)) {
      if (entry.path().extension() != ".lua") {
        continue;
      }
      std::ifstream in(entry.path(), std::ios::binary);
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      std::string message;
      EXPECT_EQ(Load(source, &message), 0) << entry.path().filename().string() << ": " << message;
      ++files;
    }
    EXPECT_GT(files, 20);
  }

  // The battle behind the launcher (battle.lua): silent unless Options > Battle sound plays it, and the player's
  // volumes back once it ends.
  class LuaLauncherBattleSound : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/battle.lua", std::ios::binary);
      ASSERT_TRUE(in.good());
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      Run(R"(
        function LOG() end
        function WARN() end
        function HasCommandLineArg() return false end
        options = {}
        music = { NotifyBattle = 'faf', StartBattleMusic = 'faf', StartPeaceMusic = 'faf', PlayMusic = 'faf' }
        function import(path)
          if path == '/lua/user/prefs.lua' then
            return { GetOption = function(key) return options[key] end }
          elseif path == '/lua/UserMusic.lua' then
            return music
          end
          return {}
        end
        volumes = { World = 0.8, VO = 0.6, Music = 0.5, Interface = 0.7 }
        function GetVolume(category) return volumes[category] end
        function SetVolume(category, value) volumes[category] = value end
        frontEnd = {}
        function GetFrontEndData(key) return frontEnd[key] end
        function SetFrontEndData(key, value) frontEnd[key] = value end
        -- Forked threads run one wait at a time: Step() resumes each live one once.
        threads = {}
        function ForkThread(fn) table.insert(threads, coroutine.create(fn)) end
        function WaitSeconds() coroutine.yield() end
        function Step()
          for _, thread in threads do
            if coroutine.status(thread) ~= 'dead' then
              local ok, why = coroutine.resume(thread)
              if not ok then error(why) end
            end
          end
        end
        function Alive()
          for _, thread in threads do
            if coroutine.status(thread) ~= 'dead' then return true end
          end
          return false
        end
        inBattle = true
        function SessionIsActive() return inBattle end
        function SessionGetScenarioInfo() return { Options = { ScfaMenuBattle = true } } end
        function ExitGame() end
        commands = {}
        function ConExecute(command) table.insert(commands, command) end
        function LastCommand(prefix)
          for i = table.getn(commands), 1, -1 do
            if string.find(commands[i], prefix, 1, true) == 1 then return commands[i] end
          end
          return nil
        end)");
      Run(source);
    }
  };

  TEST_F(
    LuaLauncherBattleSound,
    SilentByDefaultAndBackAfterwards
  )
  {
    Run("SilenceBattle()");
    EXPECT_EQ(Num("return volumes.World"), 0.0);
    EXPECT_EQ(Num("return volumes.VO"), 0.0);
    EXPECT_EQ(Num("return volumes.Music"), 0.5);                      // the launcher's own menu music
    EXPECT_NEAR(Num("return volumes.Interface"), 0.7, 1e-6);          // its clicks
    EXPECT_EQ(Str("return type(music.StartPeaceMusic)"), "function"); // FAF's game music no longer plays
    Run("SilenceBattle()"); // a second build of the game's UI keeps the player's values, not the zeros
    Run("RestoreSound()");
    EXPECT_NEAR(Num("return volumes.World"), 0.8, 1e-6);
    EXPECT_NEAR(Num("return volumes.VO"), 0.6, 1e-6);
    Run("volumes.World = 0.3 RestoreSound()"); // nothing kept any more: nothing changes
    EXPECT_NEAR(Num("return volumes.World"), 0.3, 1e-6);
  }

  TEST_F(
    LuaLauncherBattleSound,
    TheOptionPlaysTheBattle
  )
  {
    Run("options.scfa_menu_battle_sound = true SilenceBattle()");
    EXPECT_NEAR(Num("return volumes.World"), 0.8, 1e-6);
    EXPECT_EQ(Str("return music.StartPeaceMusic"), "faf");
    EXPECT_TRUE(Bool("return frontEnd.scfa_battle_volumes == nil"));
  }

  TEST_F(
    LuaLauncherBattleSound,
    TheFrontEndPutsTheVolumesBack
  )
  {
    // The battle ended some other way (the game closed it): the front end's launcher restores them.
    Run("SilenceBattle() FrontEnd()");
    EXPECT_NEAR(Num("return volumes.World"), 0.8, 1e-6);
    EXPECT_NEAR(Num("return volumes.VO"), 0.6, 1e-6);
  }

  TEST_F(
    LuaLauncherBattleSound,
    TheWatchFollowsTheOptionsPage
  )
  {
    Run("SilenceBattle() Step()"); // the watch waits its first second
    // Options > Apply during the battle sets the effects volume again (and saves it): down again at once.
    Run("options.fx_volume = 50 volumes.World = 0.5 Step()");
    EXPECT_EQ(Num("return volumes.World"), 0.0);
    EXPECT_NEAR(Num("return frontEnd.scfa_battle_volumes.World"), 0.5, 1e-6);
    // Battle sound turned on while the battle runs: sound and FAF's music come back at once.
    Run("options.scfa_menu_battle_sound = true Step()");
    EXPECT_NEAR(Num("return volumes.World"), 0.5, 1e-6);
    EXPECT_NEAR(Num("return volumes.VO"), 0.6, 1e-6);
    EXPECT_EQ(Str("return music.StartPeaceMusic"), "faf");
    // And off again: silent again.
    Run("options.scfa_menu_battle_sound = false Step()");
    EXPECT_EQ(Num("return volumes.World"), 0.0);
    EXPECT_EQ(Str("return type(music.StartPeaceMusic)"), "function");
  }

  TEST_F(
    LuaLauncherBattleSound,
    AMatchEndsTheWatch
  )
  {
    // A FAF match ends the battle: silent while its session closes, the watch stops, and the match's UI (the
    // gamemain hook) puts the player's volumes and FAF's music back.
    Run("SilenceBattle() Step() EndForMatch() Step()");
    EXPECT_EQ(Num("return volumes.World"), 0.0);
    EXPECT_FALSE(Bool("return Alive()"));
    Run("OnOtherGameUI()");
    EXPECT_NEAR(Num("return volumes.World"), 0.8, 1e-6);
    EXPECT_NEAR(Num("return volumes.VO"), 0.6, 1e-6);
    EXPECT_EQ(Str("return music.StartPeaceMusic"), "faf");
  }

  TEST_F(
    LuaLauncherBattleSound,
    AZeroSetDuringTheBattleStays
  )
  {
    // The player turns effects off in Options while the battle runs: 0 is what comes back, not the old 0.8.
    Run("SilenceBattle() Step() options.fx_volume = 0 options.vo_volume = 40 Step() Leave('Join') Step()");
    EXPECT_EQ(Num("return volumes.World"), 0.0);
    Run("FrontEnd()");
    EXPECT_EQ(Num("return volumes.World"), 0.0);
    EXPECT_NEAR(Num("return volumes.VO"), 0.4, 1e-6);
  }

  // Backdrop mode (ren_Backdrop: fewer frames, a smaller render scale while the launcher covers the battle) ends with
  // the battle, whichever way it ends, so the front end and the next game are drawn in full.
  TEST_F(
    LuaLauncherBattleSound,
    LeavingTheBattleEndsBackdropMode
  )
  {
    Run("Backdrop(true)");
    EXPECT_EQ(Str("return LastCommand('ren_Backdrop')"), "ren_Backdrop 1");
    Run("Leave('Join')");
    EXPECT_EQ(Str("return LastCommand('ren_Backdrop')"), "ren_Backdrop 0");
    Run("Backdrop(true) loading = true EndForMatch()");
    EXPECT_EQ(Str("return LastCommand('ren_Backdrop')"), "ren_Backdrop 0");
    Run("Backdrop(true) FrontEnd()");
    EXPECT_EQ(Str("return LastCommand('ren_Backdrop')"), "ren_Backdrop 0");
  }

  TEST_F(
    LuaLauncherBattleSound,
    NoSoundGivesNoVolumes
  )
  {
    // With /nosound the engine's GetVolume pushes nothing and hands back its argument.
    Run("function GetVolume(category) return category end SilenceBattle() Step() Step() RestoreSound()");
    EXPECT_EQ(Num("return volumes.World"), 0.0); // the stub keeps the last SetVolume: never a string
    EXPECT_TRUE(Bool("return frontEnd.scfa_battle_volumes == false"));
    EXPECT_TRUE(Bool("return Alive()"));
  }

  TEST_F(
    LuaLauncherFiles,
    MenuSettingsReuseProfileOptionsWithoutChangingClassicSections
  )
  {
    Run(R"(
      function GetDisplayScale() return 1 end
      function FafOnline_DesktopNotice() end
      function import(path) return { OnMenuChosen = menuChanged } end
      function menuChanged() end
      options = { ui = { items = { { key = 'ui_scale', custom = { states = {} } } } } }
    )");
    for (const char* file : {"/../../../../lua/options/options.lua", "/optionspage.lua"}) {
      std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + file, std::ios::binary);
      ASSERT_TRUE(in.good()) << file;
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    }
    Run(R"(
      view = LauncherSections(options)
      menu = {}
      for _, item in view.menu.items do
        if item.key then menu[item.key] = item end
      end
    )");
    EXPECT_TRUE(Bool("return options.menu == nil and view.ui ~= options.ui"));
    EXPECT_TRUE(Bool("return view.ui.items[1].key == 'ui_scale' and view.ui.items[2].key == 'ui_scale_auto'"));
    EXPECT_EQ(Num("return table.getn(view.ui.items)"), 2.0);
    EXPECT_TRUE(Bool("return menu.menu_scale == options.ui.items[1] and menu.menu_text_scale.set == menuChanged"));
    EXPECT_TRUE(Bool("return menu.scfa_menu_ice_debug.default == false"));
    EXPECT_TRUE(Bool("return menu.scfa_menu_ice_scale.default == 0"));
    Run(R"(
      iceSizes = {}
      for _, size in menu.scfa_menu_ice_scale.custom.states do
        iceSizes[size.key] = size.text
      end
    )");
    EXPECT_EQ(Str("return iceSizes[0]"), "Match in-game UI scale");
    EXPECT_EQ(Str("return iceSizes[50]"), "50%");
    EXPECT_EQ(Str("return iceSizes[100]"), "100%");
    EXPECT_EQ(Str("return iceSizes[300]"), "300%");
    EXPECT_TRUE(Bool("return menu.scfa_menu_toasts.default and menu.scfa_menu_desktop.default"));
    EXPECT_TRUE(Bool("return menu.scfa_discord_status.default and menu.scfa_discord_join.default"));
    EXPECT_TRUE(Bool("return menu.scfa_menu_battle and menu.scfa_auto_update and menu.scfa_reduce_motion ~= nil"));
  }

  TEST_F(
    LuaLauncherFiles,
    TheOptionsFileCompiles
  )
  {
    std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/../../../../lua/options/options.lua", std::ios::binary);
    ASSERT_TRUE(in.good());
    const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    std::string message;
    EXPECT_EQ(Load(source, &message), 0) << message;
  }
} // namespace
