// Package fafwrap decides which game FAF's Java client should start (docs/network/LEGACY_GPGNET.md). The client's
// "Executable decorator" setting puts scfa-faf-wrap in front of the game's command line:
//
//	"C:\...\scfa-faf-wrap.exe" %s
//
// so the wrapper gets FAF's exe and the game's arguments. A FAF Develop game or replay (its /init file is FAF
// Develop's) goes to the engine beside the wrapper, when that engine takes the legacy launch; anything else goes to
// FAF's exe unchanged. The client keeps writing FAF's exe and patching it; the engine beside the wrapper is never
// touched.
package fafwrap

import (
	"bytes"
	"errors"
	"os"
	"path/filepath"
	"strings"
)

// LegacyMod is the featured mod whose games go to the engine.
const LegacyMod = "fafdevelop"

// EngineEnv names an engine exe to start in place of the one beside the wrapper (tests, a build of one's own).
const EngineEnv = "SCFA_FAF_WRAP_ENGINE"

// Plan is what the wrapper starts.
type Plan struct {
	Exe    string
	Args   []string
	Engine bool   // the engine beside the wrapper, not FAF's exe
	Reason string // why, for the log
}

// TakesLegacy tells whether an engine exe takes the legacy launch for a featured mod: its version resource's
// ScfaLegacyGpgNet lists it (src/moho/app/MohoVersion.rc). Older releases have no such value and refuse /gpgnet.
type TakesLegacy func(engine, mod string) bool

// Decide picks the game for one start. args is the wrapper's command line after its own name: FAF's exe, then the
// game's arguments. self is the wrapper's own path; engine, when not empty, overrides the engine beside it; takes
// reads the engine's version resource.
func Decide(args []string, self, engine string, takes TakesLegacy) (Plan, error) {
	if len(args) == 0 {
		return Plan{}, errors.New("no game on the command line: set the client's executable decorator to \"<wrapper>\" %s")
	}
	original := strings.Trim(args[0], "\"")
	gameArgs := append([]string(nil), args[1:]...)
	keep := Plan{Exe: original, Args: gameArgs}

	initIndex := -1
	for i := 0; i+1 < len(gameArgs); i++ {
		if strings.EqualFold(gameArgs[i], "/init") {
			initIndex = i + 1
			break
		}
	}
	if initIndex < 0 {
		keep.Reason = "no /init on the command line"
		return keep, nil
	}
	initPath := gameArgs[initIndex]
	if !filepath.IsAbs(initPath) {
		initPath = filepath.Join(filepath.Dir(original), initPath)
	}
	if !IsLegacyModInit(initPath) {
		keep.Reason = "not a " + LegacyMod + " game (" + filepath.Base(initPath) + ")"
		return keep, nil
	}

	if engine == "" {
		engine = filepath.Join(filepath.Dir(self), "main_x64.exe")
	}
	if _, err := os.Stat(engine); err != nil {
		keep.Reason = "a " + LegacyMod + " game, but no engine at " + engine
		return keep, nil
	}
	if takes == nil || !takes(engine, LegacyMod) {
		keep.Reason = "a " + LegacyMod + " game, but " + engine + " doesn't take the legacy launch (an older release?)"
		return keep, nil
	}
	// The engine runs from its own folder: the init file goes by its full path, as the engine looks a relative one up
	// beside itself.
	gameArgs[initIndex] = initPath
	return Plan{Exe: engine, Args: gameArgs, Engine: true, Reason: "a " + LegacyMod + " game"}, nil
}

// IsLegacyModInit tells whether an init file is FAF Develop's: named init_fafdevelop.lua, or with the bytes of
// init_fafdevelop.lua beside it (the client copies the featured mod's init file to init.lua). Unreadable or empty
// files never match.
func IsLegacyModInit(path string) bool {
	modInit := "init_" + LegacyMod + ".lua"
	if strings.EqualFold(filepath.Base(path), modInit) {
		return true
	}
	initBytes, err := os.ReadFile(path)
	if err != nil || len(initBytes) == 0 {
		return false
	}
	modBytes, err := os.ReadFile(filepath.Join(filepath.Dir(path), modInit))
	return err == nil && bytes.Equal(initBytes, modBytes)
}
