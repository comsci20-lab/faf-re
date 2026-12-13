package main

import (
	"errors"
	"os"
	"os/exec"
	"path/filepath"
	"slices"
	"strings"
	"testing"
	"time"
)

// Issue #196: a game whose server crashes goes on in a new server, once: the same arguments past the lobby, recovering
// from the first server's out folder into a new one. A second crash ends the lobby as failed.
func TestCrashedGameGoesOnInANewServer(t *testing.T) {
	m := testManager(t)
	m.cfg.autosaveBeats = 300
	exe, err := os.Executable()
	if err != nil {
		t.Fatal(err)
	}
	m.cfg.serverBin = exe
	t.Setenv("SERVER_HOST_FAKE_SERVER", "crash")
	dir := t.TempDir()
	out := filepath.Join(dir, "out")
	l := &Lobby{ID: "l1", State: "game", Phase: "game", Beat: 620, Dir: dir, done: make(chan struct{})}
	l.args = []string{"--match", filepath.Join(dir, "match.lua"), "--out", out, "--lobby-seconds", "300",
		"--start-when-ready", "0.5", "--autosave-beats", "300", "/init", "init.lua"}
	l.outDir = out
	saveIn(t, out)
	cmd := exec.Command(exe, l.args...)
	cmd.Dir = dir
	logf, err := os.Create(filepath.Join(dir, "server.log"))
	if err != nil {
		t.Fatal(err)
	}
	cmd.Stdout, cmd.Stderr = logf, logf
	if err := cmd.Start(); err != nil {
		t.Fatal(err)
	}
	m.mu.Lock()
	l.proc, l.PID = cmd.Process, cmd.Process.Pid
	m.lobbies[l.ID] = l
	m.mu.Unlock()
	go m.wait(l, cmd, logf)
	firstPID := cmd.Process.Pid

	if err := os.WriteFile(filepath.Join(dir, "crash-now"), nil, 0o644); err != nil {
		t.Fatal(err)
	}
	var args []byte
	for i := 0; i < 200 && len(args) == 0; i++ {
		time.Sleep(50 * time.Millisecond)
		args, _ = os.ReadFile(filepath.Join(dir, "recovered-args.txt"))
	}
	got := strings.Split(string(args), "\n")
	want := []string{"--match", filepath.Join(dir, "match.lua"), "--autosave-beats", "300", "/init", "init.lua",
		"--recover", out, "--out", filepath.Join(dir, "out-r1")}
	if !slices.Equal(got, want) {
		t.Fatalf("the recovering server's arguments:\n got %q\nwant %q", got, want)
	}
	m.mu.Lock()
	if l.Recoveries != 1 || l.State != "game" || l.PID == firstPID || len(l.Warnings) != 1 || l.Warnings[0].Code != "recovered" ||
		!strings.Contains(l.Warnings[0].Text, "beat 620") {
		t.Errorf("after the recovery: recoveries %d, state %s, pid %d (first %d), warnings %+v", l.Recoveries, l.State, l.PID, firstPID, l.Warnings)
	}
	m.mu.Unlock()
	if _, err := os.Stat(filepath.Join(dir, "server-r1.log")); err != nil {
		t.Errorf("the recovering server's log: %v", err)
	}

	// It crashes too: no third server, though the new one saved too.
	saveIn(t, filepath.Join(dir, "out-r1"))
	if err := os.WriteFile(filepath.Join(dir, "crash-again"), nil, 0o644); err != nil {
		t.Fatal(err)
	}
	select {
	case <-l.done:
	case <-time.After(10 * time.Second):
		t.Fatal("the lobby didn't end after the second crash")
	}
	m.mu.Lock()
	defer m.mu.Unlock()
	if l.State != "failed" || l.Recoveries != 1 {
		t.Errorf("after the second crash: state %s, recoveries %d", l.State, l.Recoveries)
	}
}

// saveIn puts an autosave in a server's out folder, as `--autosave-beats` writes them.
func saveIn(t *testing.T, out string) {
	t.Helper()
	if err := os.MkdirAll(filepath.Join(out, "autosave"), 0o755); err != nil {
		t.Fatal(err)
	}
	if err := os.WriteFile(filepath.Join(out, "autosave", "MP_test_server.scfamp"), []byte("save"), 0o644); err != nil {
		t.Fatal(err)
	}
}

// Only a server that stopped on its own in a game that was saved and hadn't ended, with autosaves on, is started again.
func TestOnlyACrashInTheGameIsRecovered(t *testing.T) {
	m := testManager(t)
	out := t.TempDir()
	exit := func(code int) error {
		cmd := exec.Command(os.Args[0], "-test.run=^$")
		cmd.Env = append(os.Environ(), "SERVER_HOST_FAKE_SERVER=exit", "SERVER_HOST_FAKE_EXIT="+string(rune('0'+code)))
		return cmd.Run()
	}
	game := func() *Lobby { return &Lobby{Phase: "game", outDir: out} }
	crash := exit(3)
	var ee *exec.ExitError
	if !errors.As(crash, &ee) || ee.ExitCode() != 3 {
		t.Fatalf("the stand-in's exit: %v", crash)
	}
	if m.shouldRecover(game(), crash) {
		t.Error("recovered with autosaves off")
	}
	m.cfg.autosaveBeats = 300
	if m.shouldRecover(game(), crash) {
		t.Error("recovered before the game's first autosave")
	}
	saveIn(t, out)
	if !m.shouldRecover(game(), crash) {
		t.Error("a crash in the game isn't recovered")
	}
	for _, code := range []int{2, 4, 5} {
		if m.shouldRecover(game(), exit(code)) {
			t.Errorf("the server's own end, exit %d, was recovered", code)
		}
	}
	if m.shouldRecover(game(), nil) {
		t.Error("a game that ended was recovered")
	}
	if m.shouldRecover(&Lobby{Phase: "lobby", outDir: out}, crash) {
		t.Error("a crash in the lobby was recovered")
	}
	if m.shouldRecover(&Lobby{Phase: "game", outDir: out, stopAsked: true}, crash) {
		t.Error("a stopped game was recovered")
	}
	if m.shouldRecover(&Lobby{Phase: "game", outDir: out, Recoveries: 1}, crash) {
		t.Error("a game was recovered twice")
	}
	// A crash after the game ended (the server reports "game" until it exits).
	if err := os.WriteFile(filepath.Join(out, "result.json"), []byte("{}"), 0o644); err != nil {
		t.Fatal(err)
	}
	if m.shouldRecover(game(), crash) {
		t.Error("a game that had ended was recovered")
	}
}
