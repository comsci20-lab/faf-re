package main

// The game's updater starts setup, then quits (src/moho/app/LauncherUpdates.cpp): setup waits for the game to end
// (--wait-pid), installs the release the game downloaded and checked (--package, --manifest), writes the outcome
// for the game's next start (--result) and, when the player chose Restart, starts the game again (--relaunch-file).

import (
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"time"

	"faf-main/tools/releasesig"
)

// failure is the last error run printed, for --result.
var failure string

// installedTag is the release run installed, for --result.
var installedTag string

func fail(err error) {
	failure = err.Error()
	fmt.Fprintln(os.Stderr, "\nerror:", err)
}

func runUpdate(o options) int {
	if o.waitPid > 0 {
		fmt.Printf("Waiting for the game (process %d) to end...\n", o.waitPid)
		waitForProcess(o.waitPid)
		fmt.Println("It ended.")
		// Windows lets go of the exe a moment after its process ends; setup's checks refuse while it holds it.
		if sys, err := newSystem(o); err == nil {
			exe := filepath.Join(sys.installDir, sys.exeName)
			for i := 0; i < 60; i++ {
				if running, _ := engineRunning(exe); !running {
					break
				}
				time.Sleep(500 * time.Millisecond)
			}
		}
	}
	code := run(o)
	if code != 0 && failure == "" {
		failure = "setup stopped"
	}
	if o.resultFile != "" {
		text, _ := json.Marshal(map[string]any{"tag": installedTag, "ok": code == 0, "message": failure,
			"written": time.Now().UTC().Format(time.RFC3339)})
		os.MkdirAll(filepath.Dir(o.resultFile), 0o755)
		os.WriteFile(o.resultFile, text, 0o644)
	}
	if o.relaunchFile != "" {
		if err := relaunch(o.relaunchFile); err != nil {
			fmt.Fprintln(os.Stderr, "The game could not be started again:", err)
		}
	}
	return code
}

// relaunch starts the program the file names, once, and removes the file.
func relaunch(file string) error {
	data, err := os.ReadFile(file)
	if errors.Is(err, os.ErrNotExist) {
		return nil // the player didn't ask for a restart
	}
	if err != nil {
		return err
	}
	os.Remove(file)
	var what struct {
		Program string   `json:"program"`
		Args    []string `json:"args"`
	}
	if err := json.Unmarshal(data, &what); err != nil || what.Program == "" {
		return fmt.Errorf("%s doesn't say what to start", file)
	}
	cmd := exec.Command(what.Program, what.Args...)
	cmd.Dir = filepath.Dir(what.Program)
	if err := cmd.Start(); err != nil {
		return err
	}
	fmt.Printf("Started %s again.\n", filepath.Base(what.Program))
	return cmd.Process.Release()
}

// manifestFile is one file of a release.json (tools/release/release_manifest.py).
type manifestFile struct {
	SHA256  string `json:"sha256"`
	Package string `json:"package"`
	Setup   string `json:"setup"`
}

type releaseManifest struct {
	Schema int                     `json:"schema"`
	Tag    string                  `json:"tag"`
	Files  map[string]manifestFile `json:"files"`
}

// verifyRelease checks a signature against the release key; tests use a key of their own.
var verifyRelease = releasesig.Verify

// checkManifest reads a release.json and checks its signature (the bytes in sig) against the release key.
func checkManifest(data, sig []byte) (*releaseManifest, error) {
	if err := verifyRelease(data, sig); err != nil {
		return nil, fmt.Errorf("release.json: %w", err)
	}
	var m releaseManifest
	if err := json.Unmarshal(data, &m); err != nil {
		return nil, fmt.Errorf("release.json: %w", err)
	}
	if m.Schema != 1 {
		return nil, fmt.Errorf("release.json is of schema %d, which this setup doesn't read", m.Schema)
	}
	return &m, nil
}

// applyManifest takes the package's SHA-256 from a signed release.json on disk (--manifest, signature next to it
// as release.json.sig); a sum from SHA256SUMS.txt that differs is an error.
func applyManifest(p *pkgSource, path string) error {
	data, err := os.ReadFile(path)
	if err != nil {
		return err
	}
	sig, err := os.ReadFile(path + ".sig")
	if err != nil {
		return fmt.Errorf("no signature next to %s: %w", filepath.Base(path), err)
	}
	m, err := checkManifest(data, sig)
	if err != nil {
		return err
	}
	if err := takeDigest(p, m); err != nil {
		return err
	}
	p.manifest, p.manifestSig = data, sig
	return nil
}

func takeDigest(p *pkgSource, m *releaseManifest) error {
	if m.Tag != p.tag {
		return fmt.Errorf("release.json is for %s, the package for %s", m.Tag, p.tag)
	}
	f, ok := m.Files[p.name]
	if !ok || len(f.SHA256) != 64 {
		return fmt.Errorf("release.json doesn't list %s", p.name)
	}
	if p.sha256 != "" && p.sha256 != f.SHA256 {
		return fmt.Errorf("release.json and %s disagree on %s's SHA-256", sumsName, p.name)
	}
	p.sha256 = f.SHA256
	fmt.Println("The release's signed release.json checks against the release key.")
	return nil
}
