using System;
using System.IO;
using System.Collections.Generic;
using System.Linq;
using System.Text;

// Exercises installer behavior only in a unique temporary fixture, without network access.
internal static class BuilderTests
{
    static void Assert(bool condition, string message) { if (!condition) throw new Exception(message); }
    static void Reject(Action action, string message)
    {
        try { action(); }
        catch (InvalidDataException) { return; }
        catch (IOException) { return; }
        throw new Exception(message);
    }
    static void TestOfficial(string data)
    {
        const string digest = "sha256:ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
        var setup = new Dictionary<string, object> { { "name", "scfa-re-setup.exe" }, { "size", 3 }, { "digest", digest } };
        var zip = new Dictionary<string, object> { { "name", "scfa-engine-2026.12.004-x64.zip" } };
        var release = new Dictionary<string, object> {
            { "tag_name", "2026.12.004" }, { "draft", false }, { "prerelease", false },
            { "assets", new object[] { setup, zip, new Dictionary<string, object> { { "name", "release.json" } },
                new Dictionary<string, object> { { "name", "release.json.sig" } } } }
        };
        var version = Setup.OfficialVersion(release);
        Assert(version.Official && version.Revision == "2026.12.004", "Wrong x64 release");
        Setup.VerifySetup(version, Encoding.ASCII.GetBytes("abc"));
        Reject(() => Setup.VerifySetup(version, Encoding.ASCII.GetBytes("abd")), "Accepted corrupt setup");
        version.SetupSize++;
        Reject(() => Setup.VerifySetup(version, Encoding.ASCII.GetBytes("abc")), "Accepted wrong size");
        release["prerelease"] = true;
        Reject(() => Setup.OfficialVersion(release), "Accepted preview");
        release["prerelease"] = false;
        zip["name"] = "scfa-engine-2026.12.004-x86.zip";
        Reject(() => Setup.OfficialVersion(release), "Accepted x86-only release");
        zip["name"] = "scfa-engine-2026.12.004-x64.zip";
        setup.Remove("digest");
        Reject(() => Setup.OfficialVersion(release), "Accepted absent digest");

        string target = Setup.OfficialTarget(data);
        Assert(target != Path.Combine(data, "bin_x64"), "Would replace the custom engine");
        FakeEngine(target);
        Reject(() => Setup.OfficialTarget(data), "Accepted an unrelated folder");
        File.WriteAllText(Path.Combine(target, "scfa-re-setup.json"), "{\"version\":\"2026.12.004\"}");
        Assert(Setup.OfficialTag(Setup.OfficialTarget(data)) == version.Revision, "Missed official update target");
        Reject(() => Setup.InstallHooks(target), "Patched official hooks");
        Reject(() => Setup.SetThreading(target, false, 1), "Patched official threading");
        Reject(() => Setup.InstallBuild(data, target, new string('a', 40), false, target), "Replaced official release");
    }
    static void FakeEngine(string directory)
    {
        Directory.CreateDirectory(Path.Combine(directory, "scfa"));
        using (var writer = new BinaryWriter(File.Create(Path.Combine(directory, "main_x64.exe"))))
        {
            writer.Write((ushort)0x5a4d); writer.BaseStream.Position = 0x3c; writer.Write(64);
            writer.BaseStream.Position = 64; writer.Write((uint)0x4550); writer.Write((ushort)0x8664);
        }
        File.WriteAllText(Path.Combine(directory, "init_faf.lua"), "-- init");
    }
    internal static int Run()
    {
        string root = Path.Combine(Path.GetTempPath(), "microchip-builder-test-" + Guid.NewGuid().ToString("N"));
        try
        {
            Assert(Setup.RunningApps(new[] { "Microchip-FAF-RE-Installer", "javaw" }) == "", "Idle install blocked");
            Assert(Setup.RunningApps(new[] { "FAF-Client" }).Contains("system tray"), "Tray client missed");
            Assert(Setup.RunningApps(new[] { "ForgedAlliance" }) == "Forged Alliance", "Classic game missed");
            Assert(Setup.RunningApps(new[] { "main_x86" }) == "FAF-RE", "x86 game missed");
            string both = Setup.RunningApps(new[] { "faf-client", "main_x64", "main_x64" });
            Assert(both.Contains("FAF client") && both.EndsWith(", FAF-RE"), "Concurrent client and game missed");
            Assert(Setup.RunningApps(new string[0]) == "", "Exited processes still block retry");
            string data = Path.Combine(root, "FAF Data"), engine = Path.Combine(data, "bin_x64"), custom = Path.Combine(root, "Custom engine");
            Directory.CreateDirectory(Path.Combine(data, "bin"));
            File.WriteAllText(Path.Combine(data, "fa_path.lua"), "-- local path");
            File.WriteAllText(Path.Combine(data, "bin", "init_faf.lua"), "-- local init");
            TestOfficial(data);
            string prefs = Path.Combine(root, "client.prefs");
            string original = "{\"forgedAlliance\":{\"executionDirectory\":\"\"},\"keep\":123}";
            File.WriteAllText(prefs, original);
            Assert(Setup.Detect(prefs, new[] { engine }).Count == 0, "Unexpected engine detection");
            FakeEngine(custom);
            Assert(!Setup.LagTestInstalled(custom) && !Setup.LagTestCurrent(custom), "Detected missing Lag Test as installed");
            try { Setup.Connect(custom, prefs); throw new Exception("Unknown client capability was accepted"); }
            catch (IOException) { }
            Assert(File.ReadAllText(prefs) == original, "Failed connect rewrote client preferences");
            var previous = Setup.ReadSettings(prefs);
            Setup.GameSettings(previous)["executionDirectory"] = custom;
            Setup.GameSettings(previous)["executableDecorator"] = "\"" + Path.Combine(custom, "main_x64.exe") + "\" /con test";
            File.WriteAllText(prefs, Setup.Json.Serialize(previous));
            Assert(Setup.Detect(prefs, new[] { engine }).Single() == custom, "Configured engine detection");
            var configured = Setup.ReadSettings(prefs);
            Setup.GameSettings(configured)["executionDirectory"] = "";
            File.WriteAllText(prefs, Setup.Json.Serialize(configured));
            Assert(Setup.Detect(prefs, new[] { engine }).Single() == custom, "Executable command detection");
            File.WriteAllText(prefs, original);
            string output = Path.Combine(root, "output"); FakeEngine(output);
            // A real build carries its own scfa Lua; the installer copies it as built.
            string builtLobby = Path.Combine(output, "scfa", "lua", "ui", "lobby");
            Directory.CreateDirectory(builtLobby);
            foreach (string name in Setup.Hooks) File.WriteAllBytes(Path.Combine(builtLobby, name), Setup.Resource(name));
            File.WriteAllBytes(Path.Combine(output, "dxcompiler.dll"), new byte[] { 1, 2, 3 });
            File.WriteAllBytes(Path.Combine(output, "dxil.dll"), new byte[] { 4, 5, 6 });
            File.WriteAllText(Path.Combine(output, "scfa-lua.nx2"), "selected revision archive");
            File.WriteAllText(Path.Combine(output, "scfa-ui.nx2"), "matching UI");
            string backup = Setup.InstallBuild(data, output, new string('a', 40), false);
            Assert(File.ReadAllText(Path.Combine(engine, "scfa-ui.nx2")) == "matching UI", "Missing UI archive");
            Assert(File.ReadAllText(prefs) == original, "Build modified FAF settings");
            Assert(Setup.IsEngine(engine), "Build did not install engine");
            Assert(File.ReadAllText(Path.Combine(engine, "scfa-lua.nx2")) == "selected revision archive", "Missing build archive");
            Assert(File.ReadAllText(Path.Combine(engine, "init_faf.lua")) == "-- local init", "Initialization scripts");
            foreach (string name in Setup.Hooks)
                Assert(File.ReadAllBytes(Path.Combine(engine, "scfa", "lua", "ui", "lobby", name)).SequenceEqual(Setup.Resource(name)), "Lag Test payload");
            Assert(Setup.Threading(engine)[0] == 0 && Setup.Threading(engine)[1] == Setup.MaximumWorkers, "Default threading selection");
            int chosenWorkers = Math.Min(2, Setup.MaximumWorkers);
            Setup.SetThreading(engine, true, chosenWorkers);
            string lobbyPath = Path.Combine(engine, "scfa", "lua", "ui", "lobby", "lobby.lua");
            Assert(File.ReadAllText(lobbyPath).Contains("local microchipSimWorkers = " + chosenWorkers), "Enabled worker count not applied");
            Assert(Setup.Threading(engine)[0] == 1 && Setup.Threading(engine)[1] == chosenWorkers, "Threading selection not persisted");
            Setup.InstallHooks(engine);
            Assert(File.ReadAllText(lobbyPath).Contains("local microchipSimWorkers = " + chosenWorkers), "Hook update lost threading setting");
            Setup.InstallBuild(data, output, new string('a', 40), false);
            Assert(File.ReadAllText(lobbyPath).Contains("local microchipSimWorkers = " + chosenWorkers), "Engine update lost threading setting");
            Setup.SetThreading(engine, false, chosenWorkers);
            Assert(File.ReadAllText(lobbyPath).Contains("local microchipSimWorkers = 0"), "Threading disable not applied");
            Assert(Setup.Threading(engine)[0] == 0 && Setup.Threading(engine)[1] == chosenWorkers, "Disabled selection lost worker count");
            try { Setup.SetThreading(engine, true, Setup.MaximumWorkers + 1); throw new Exception("Accepted excessive worker count"); }
            catch (ArgumentOutOfRangeException) { }
            Assert(File.ReadAllText(prefs) == original, "Threading changed FAF client settings");
            Assert(Setup.LagTestInstalled(engine) && Setup.LagTestCurrent(engine), "Current Lag Test not detected with custom worker setting");
            string scorePath = Path.Combine(engine, "scfa", "lua", "ui", "lobby", "connectionscore.lua");
            File.WriteAllText(scorePath, "-- old version");
            Assert(Setup.LagTestInstalled(engine) && !Setup.LagTestCurrent(engine), "Outdated Lag Test not detected");
            File.Delete(scorePath);
            Assert(!Setup.LagTestInstalled(engine) && !Setup.LagTestCurrent(engine), "Incomplete Lag Test not detected");
            Setup.InstallHooks(engine);
            byte[] before = File.ReadAllBytes(Path.Combine(engine, "main_x64.exe"));
            Setup.InstallHooks(engine);
            Assert(File.ReadAllBytes(Path.Combine(engine, "main_x64.exe")).SequenceEqual(before), "Hook install replaced engine");
            Assert(File.ReadAllText(prefs) == original, "Lag Test changed FAF settings");
            Setup.InstallBuild(data, output, new string('b', 40), false, custom);
            Assert(File.Exists(Path.Combine(custom, "microchip-install.json")), "Update ignored the detected custom directory");
            Assert(File.ReadAllText(prefs) == original, "Custom engine update changed FAF settings");
            Assert((string)Setup.Json.Deserialize<Dictionary<string, object>>(File.ReadAllText(Path.Combine(custom, "microchip-install.json")))["revision"] == new string('b', 40), "Selected version was not recorded");
            File.Delete(Path.Combine(output, "dxil.dll"));
            try { Setup.InstallBuild(data, output, new string('c', 40), false); throw new Exception("Accepted incomplete build"); }
            catch (FileNotFoundException) { }
            Assert(File.ReadAllBytes(Path.Combine(engine, "main_x64.exe")).SequenceEqual(before), "Failed build changed installed engine");
            var settings = Setup.ReadSettings(prefs); var game = Setup.GameSettings(settings);
            game["executionDirectory"] = engine;
            File.WriteAllText(prefs, Setup.Json.Serialize(settings));
            Assert((int)settings["keep"] == 123 && (string)game["executionDirectory"] == engine, "Client preferences");
            Assert(Setup.UsesX64(prefs, engine), "x64 mode not detected");
            Setup.UseClassic(data, prefs);
            game = Setup.GameSettings(Setup.ReadSettings(prefs));
            Assert(!Setup.UsesX64(prefs, engine) && !game.ContainsKey("executionDirectory") && (string)game["executableDecorator"] == "\"%s\"", "Classic mode not restored");
            Assert((int)Setup.ReadSettings(prefs)["keep"] == 123, "Classic mode lost other settings");
            string oldPrefs = File.ReadAllText(prefs);
            string enginePath = Path.Combine(engine, "main_x64.exe");
            File.WriteAllText(enginePath, "rollback sentinel");
            var writes = new Dictionary<string, byte[]> { { enginePath, new byte[] { 1 } }, { prefs, Encoding.UTF8.GetBytes("changed") } };
            using (var locked = new FileStream(prefs, FileMode.Open, FileAccess.Read, FileShare.Read))
            {
                try { Setup.WriteFiles(data, writes); throw new Exception("Expected locked-file failure"); }
                catch (IOException) { }
            }
            Assert(File.ReadAllText(enginePath) == "rollback sentinel" && File.ReadAllText(prefs) == oldPrefs, "Rollback did not preserve files");
            Assert(File.Exists(Path.Combine(backup, "restore-map.json")), "Backup manifest missing");
            Assert(Directory.GetAccessControl(backup).AreAccessRulesProtected, "Backup inherited public permissions");
            string coreEngine = Path.Combine(root, "All cores engine"); FakeEngine(coreEngine);
            string coreInit = Path.Combine(coreEngine, "init_faf.lua");
            string affinityInit = "local success, processAffinityMask, systemAffinityMask = GetProcessAffinityMask()\nif success then\n    if systemAffinityMask >= 16777215 then\n        processAffinityMask = 16777212\n    elseif (systemAffinityMask >= 63) then\n        processAffinityMask = systemAffinityMask - 3\n    end\n    if processAffinityMask ~= systemAffinityMask then SetProcessAffinityMask(processAffinityMask) end\nend\n";
            string sharedInit = Path.Combine(data, "bin", "init_faf.lua");
            File.WriteAllBytes(enginePath, before);
            File.Delete(Path.Combine(engine, "init_faf.lua"));
            File.WriteAllText(sharedInit, affinityInit);
            Setup.SetThreading(engine, true, chosenWorkers, false);
            Assert(!File.Exists(Path.Combine(engine, "init_faf.lua")), "Worker settings shadowed the shared init");
            Setup.SetThreading(engine, true, chosenWorkers, true);
            Assert(File.ReadAllText(Path.Combine(engine, "init_faf.lua")).Contains("Microchip all cores:"), "No local affinity override");
            Assert(File.ReadAllText(sharedInit) == affinityInit, "Shared init changed");
            File.WriteAllText(coreInit, affinityInit);
            Setup.SetThreading(coreEngine, true, chosenWorkers, true);
            Assert(Setup.Threading(coreEngine)[2] == 1 && File.ReadAllText(coreInit).Contains("elseif false then -- Microchip all cores:"), "All-core startup guard missing");
            string appliedInit = File.ReadAllText(coreInit);
            Setup.SetThreading(coreEngine, true, chosenWorkers, true);
            Assert(File.ReadAllText(coreInit) == appliedInit, "Repeated all-core apply changed the startup script");
            File.WriteAllText(Path.Combine(data, "bin", "init_faf.lua"), affinityInit);
            File.WriteAllBytes(Path.Combine(output, "dxil.dll"), new byte[] { 4, 5, 6 });
            Setup.InstallBuild(data, output, new string('d', 40), false, coreEngine);
            Assert(File.ReadAllText(coreInit) == appliedInit, "Engine update lost all-core setting");
            string legacyTarget = Path.Combine(root, "legacy target");
            Directory.Move(Path.Combine(output, "scfa"), Path.Combine(output, "fafengine"));
            File.Move(Path.Combine(output, "scfa-lua.nx2"), Path.Combine(output, "faf-re-lua.nx2"));
            Setup.InstallBuild(data, output, new string('e', 40), false, legacyTarget);
            Assert(Setup.IsEngine(legacyTarget) && Setup.HookFolder(legacyTarget) == "fafengine"
                && File.Exists(Path.Combine(legacyTarget, "faf-re-lua.nx2")), "Legacy build asset selection");
            Setup.SetThreading(coreEngine, true, chosenWorkers, false);
            Assert(File.ReadAllText(coreInit) == affinityInit && Setup.Threading(coreEngine)[2] == 0, "Disabling all-core option did not restore original startup rule");
            File.WriteAllText(coreInit, "-- unfamiliar startup");
            string oldCoreSettings = File.ReadAllText(Path.Combine(coreEngine, "microchip-threading.json"));
            try { Setup.SetThreading(coreEngine, true, chosenWorkers, true); throw new Exception("Accepted unfamiliar affinity startup"); }
            catch (IOException) { }
            Assert(File.ReadAllText(coreInit) == "-- unfamiliar startup" && File.ReadAllText(Path.Combine(coreEngine, "microchip-threading.json")) == oldCoreSettings, "Unsupported startup changed installed files");
            Assert(Setup.Quote(@"C:\path with spaces\") == "\"C:\\path with spaces\\\\\"", "Argument quoting");
            return 0;
        }
        catch (Exception error) { File.WriteAllText(Path.Combine(Path.GetTempPath(), "microchip-builder-selftest-error.txt"), error.ToString()); return 1; }
        finally { if (Directory.Exists(root)) Directory.Delete(root, true); }
    }
}
