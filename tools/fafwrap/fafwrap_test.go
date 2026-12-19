package fafwrap

import (
	"os"
	"path/filepath"
	"reflect"
	"strings"
	"testing"
)

// layout writes a FAF bin folder (ForgedAlliance.exe, init files) and a wrapper folder with an engine beside it.
func layout(t *testing.T, initBytes string) (bin, self, engine string) {
	t.Helper()
	root := t.TempDir()
	bin = filepath.Join(root, "bin")
	wrap := filepath.Join(root, "scfa-re")
	for _, dir := range []string{bin, wrap} {
		if err := os.MkdirAll(dir, 0o755); err != nil {
			t.Fatal(err)
		}
	}
	files := map[string]string{
		filepath.Join(bin, "ForgedAlliance.exe"):  "faf exe",
		filepath.Join(bin, "init_faf.lua"):        "-- faf\n",
		filepath.Join(bin, "init_fafdevelop.lua"): "-- fafdevelop\n",
		filepath.Join(bin, "init.lua"):            initBytes,
		filepath.Join(wrap, "main_x64.exe"):       "engine",
		filepath.Join(wrap, "scfa-faf-wrap.exe"):  "wrapper",
	}
	for path, text := range files {
		if err := os.WriteFile(path, []byte(text), 0o644); err != nil {
			t.Fatal(err)
		}
	}
	return bin, filepath.Join(wrap, "scfa-faf-wrap.exe"), filepath.Join(wrap, "main_x64.exe")
}

// takes stands in for the engine's version resource: an exe whose name holds "old" is a release before the legacy
// launch.
func takes(engine, mod string) bool {
	return mod == LegacyMod && !strings.Contains(filepath.Base(engine), "old")
}

func TestAFafDevelopGameGoesToTheEngineWithTheInitFileByItsFullPath(t *testing.T) {
	bin, self, engine := layout(t, "-- fafdevelop\n")
	faf := filepath.Join(bin, "ForgedAlliance.exe")
	plan, err := Decide([]string{faf, "/init", "init.lua", "/gpgnet", "127.0.0.1:7237", "/nobugreport"}, self, "", takes)
	if err != nil {
		t.Fatal(err)
	}
	if !plan.Engine || plan.Exe != engine {
		t.Fatalf("plan %+v: want the engine %s", plan, engine)
	}
	want := []string{"/init", filepath.Join(bin, "init.lua"), "/gpgnet", "127.0.0.1:7237", "/nobugreport"}
	if !reflect.DeepEqual(plan.Args, want) {
		t.Fatalf("args %q, want %q", plan.Args, want)
	}
}

func TestAnyOtherGameGoesToFafsExeUnchanged(t *testing.T) {
	bin, self, _ := layout(t, "-- faf\n")
	faf := filepath.Join(bin, "ForgedAlliance.exe")
	args := []string{"/init", "init.lua", "/gpgnet", "127.0.0.1:7237"}
	plan, err := Decide(append([]string{"\"" + faf + "\""}, args...), self, "", takes)
	if err != nil {
		t.Fatal(err)
	}
	if plan.Engine || plan.Exe != faf || !reflect.DeepEqual(plan.Args, args) {
		t.Fatalf("plan %+v: want FAF's exe with the arguments as they were", plan)
	}

	// No /init at all, and a fafdevelop game with no engine beside the wrapper: FAF's exe too.
	if plan, _ = Decide([]string{faf, "/replay", "x.fafreplay"}, self, "", takes); plan.Engine {
		t.Fatalf("no /init: %+v", plan)
	}
	bin2, self2, _ := layout(t, "-- fafdevelop\n")
	if plan, _ = Decide([]string{filepath.Join(bin2, "ForgedAlliance.exe"), "/init", "init.lua"}, self2,
		filepath.Join(bin2, "missing.exe"), takes); plan.Engine {
		t.Fatalf("missing engine: %+v", plan)
	}

	// A release from before the legacy launch beside the wrapper refuses /gpgnet: FAF's exe plays instead.
	old := filepath.Join(filepath.Dir(self2), "main_x64_old.exe")
	if err := os.WriteFile(old, []byte("engine"), 0o644); err != nil {
		t.Fatal(err)
	}
	if plan, _ = Decide([]string{filepath.Join(bin2, "ForgedAlliance.exe"), "/init", "init.lua"}, self2, old,
		takes); plan.Engine {
		t.Fatalf("an engine without the legacy launch: %+v", plan)
	}
}

// FAF's client starts replays through the decorator too: a FAF Develop replay goes to the engine, with its file and
// replay id unchanged and the init file by its full path.
func TestAFafDevelopReplayGoesToTheEngine(t *testing.T) {
	bin, self, engine := layout(t, "-- fafdevelop\n")
	faf := filepath.Join(bin, "ForgedAlliance.exe")
	plan, err := Decide([]string{faf, "/init", "init.lua", "/replay", `C:\replays\1.fafreplay`, "/replayid", "1"}, self, "",
		takes)
	if err != nil {
		t.Fatal(err)
	}
	want := []string{"/init", filepath.Join(bin, "init.lua"), "/replay", `C:\replays\1.fafreplay`, "/replayid", "1"}
	if !plan.Engine || plan.Exe != engine || !reflect.DeepEqual(plan.Args, want) {
		t.Fatalf("plan %+v", plan)
	}
}

func TestTheInitFileIsFafDevelopsByNameOrBytes(t *testing.T) {
	bin, _, _ := layout(t, "-- fafdevelop\n")
	if !IsLegacyModInit(filepath.Join(bin, "init.lua")) {
		t.Error("init.lua with fafdevelop's bytes")
	}
	if !IsLegacyModInit(filepath.Join(bin, "INIT_FAFDEVELOP.LUA")) {
		t.Error("by name, any case")
	}
	if IsLegacyModInit(filepath.Join(bin, "init_faf.lua")) {
		t.Error("faf's init file")
	}
	if IsLegacyModInit(filepath.Join(bin, "missing.lua")) {
		t.Error("a file that isn't there")
	}
}

func TestNoGameOnTheCommandLineIsAnError(t *testing.T) {
	if _, err := Decide(nil, "wrap.exe", "", takes); err == nil {
		t.Fatal("want an error")
	}
}
