package main

import (
	"crypto/ed25519"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"os"
	"path/filepath"
	"reflect"
	"strings"
	"testing"

	"faf-main/tools/releasesig"
)

// useTestKey makes setup check signatures against a key of the test's own, and returns its private half.
func useTestKey(t *testing.T) ed25519.PrivateKey {
	public, private, err := ed25519.GenerateKey(nil)
	if err != nil {
		t.Fatal(err)
	}
	old := verifyRelease
	verifyRelease = func(data, sig []byte) error { return releasesig.VerifyWith(public, data, sig) }
	t.Cleanup(func() { verifyRelease = old })
	return private
}

// writeSignedManifest writes release.json for the files given (name -> SHA-256) and signs it with key.
func writeSignedManifest(t *testing.T, dir, tag string, key ed25519.PrivateKey, files map[string]string) string {
	entries := map[string]map[string]string{}
	for name, sum := range files {
		entries[name] = map[string]string{"sha256": sum}
	}
	data, _ := json.Marshal(map[string]any{"schema": 1, "tag": tag, "files": entries})
	path := filepath.Join(dir, "release.json")
	os.WriteFile(path, data, 0o644)
	os.WriteFile(path+".sig", ed25519.Sign(key, data), 0o644)
	return path
}

func fileSum(t *testing.T, path string) string {
	data, err := os.ReadFile(path)
	if err != nil {
		t.Fatal(err)
	}
	sum := sha256.Sum256(data)
	return hex.EncodeToString(sum[:])
}

// A signed release.json gives the package's checksum; a changed file, another key's signature, another release's
// manifest, or a manifest that disagrees with SHA256SUMS.txt is refused.
func TestManifestChecks(t *testing.T) {
	key := useTestKey(t)
	s := fakeSystem(t, "-x64.zip", "main_x64.exe")
	src := t.TempDir()
	pkg := filepath.Join(src, "faf-engine-2026.11.017-x64.zip")
	makeZip(t, pkg, []entry{{name: "main_x64.exe", body: "new"}})
	sum := fileSum(t, pkg)

	path := writeSignedManifest(t, src, "2026.11.017", key, map[string]string{filepath.Base(pkg): sum})
	p, err := localPackage(s, pkg)
	if err != nil {
		t.Fatal(err)
	}
	if err := applyManifest(p, path); err != nil || p.sha256 != sum {
		t.Fatalf("a good manifest: %v, digest %q", err, p.sha256)
	}

	// The same bytes, one changed.
	data, _ := os.ReadFile(path)
	os.WriteFile(path, []byte(strings.Replace(string(data), "2026.11.017", "2026.11.018", 1)), 0o644)
	if err := applyManifest(&pkgSource{tag: "2026.11.017", name: filepath.Base(pkg)}, path); err == nil {
		t.Error("a changed release.json passed")
	}

	// Signed by another key.
	_, other, _ := ed25519.GenerateKey(nil)
	path = writeSignedManifest(t, src, "2026.11.017", other, map[string]string{filepath.Base(pkg): sum})
	if err := applyManifest(&pkgSource{tag: "2026.11.017", name: filepath.Base(pkg)}, path); err == nil {
		t.Error("another key's signature passed")
	}

	// Another release's manifest.
	path = writeSignedManifest(t, src, "2026.11.016", key, map[string]string{filepath.Base(pkg): sum})
	if err := applyManifest(&pkgSource{tag: "2026.11.017", name: filepath.Base(pkg)}, path); err == nil {
		t.Error("another release's manifest passed")
	}

	// A sum from SHA256SUMS.txt that differs.
	path = writeSignedManifest(t, src, "2026.11.017", key, map[string]string{filepath.Base(pkg): sum})
	bad := &pkgSource{tag: "2026.11.017", name: filepath.Base(pkg), sha256: strings.Repeat("0", 64)}
	if err := applyManifest(bad, path); err == nil {
		t.Error("a manifest that disagrees with SHA256SUMS.txt passed")
	}
}

// --adopt: an install over a hand install keeps nothing aside, and --uninstall then leaves the folder empty.
func TestAdoptKeepsNoOriginals(t *testing.T) {
	s := fakeSystem(t, "-x64.zip", "main_x64.exe")
	os.MkdirAll(s.installDir, 0o755)
	os.WriteFile(filepath.Join(s.installDir, "main_x64.exe"), []byte("hand install"), 0o644)
	src := t.TempDir()
	pkg := filepath.Join(src, "faf-engine-2026.11.017-x64.zip")
	makeZip(t, pkg, []entry{{name: "main_x64.exe", body: "new"}, {name: "fafengine/a.lua", body: "a"}})
	writeSums(t, src, filepath.Base(pkg))
	p, err := localPackage(s, pkg)
	if err != nil {
		t.Fatal(err)
	}
	if err := install(s, options{noShortcut: true, yes: true, adopt: true}, p); err != nil {
		t.Fatal(err)
	}
	m, _ := readManifest(s.installDir)
	if m == nil || len(m.Originals) != 0 {
		t.Fatalf("originals kept: %+v", m)
	}
	if _, err := os.Stat(filepath.Join(s.installDir, originalsName)); !os.IsNotExist(err) {
		t.Errorf("%s exists: %v", originalsName, err)
	}
	if err := uninstall(s, options{yes: true}); err != nil {
		t.Fatal(err)
	}
	if got := readAll(t, s.installDir); len(got) != 0 {
		t.Errorf("after uninstall: %v", got)
	}
}

// No relaunch file: nothing starts. A file that names nothing: an error, and the file goes.
func TestRelaunchFile(t *testing.T) {
	dir := t.TempDir()
	if err := relaunch(filepath.Join(dir, "relaunch.json")); err != nil {
		t.Errorf("no file: %v", err)
	}
	bad := filepath.Join(dir, "bad.json")
	os.WriteFile(bad, []byte(`{"args": ["/init", "x"]}`), 0o644)
	if err := relaunch(bad); err == nil {
		t.Error("a file without a program passed")
	}
	if _, err := os.Stat(bad); !os.IsNotExist(err) {
		t.Error("the relaunch file stayed")
	}
}

// --result gets the outcome of a run that fails its checks, with why.
func TestResultFileOnFailure(t *testing.T) {
	dir := t.TempDir()
	result := filepath.Join(dir, "result.json")
	code := runUpdate(options{dir: filepath.Join(dir, "engine"), fafData: filepath.Join(dir, "no-faf"), yes: true,
		noShortcut: true, resultFile: result, pkg: filepath.Join(dir, "missing-x64.zip")})
	if code == 0 {
		t.Fatal("a run with no FAF and no package succeeded")
	}
	var got map[string]any
	data, err := os.ReadFile(result)
	if err != nil || json.Unmarshal(data, &got) != nil {
		t.Fatalf("result file: %v %s", err, data)
	}
	if got["ok"] != false || got["message"] == "" {
		t.Errorf("result %v", got)
	}
	if !reflect.DeepEqual(got["tag"], "") {
		t.Errorf("tag %v for a run that installed nothing", got["tag"])
	}
}
