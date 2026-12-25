// Command scfa-faf-wrap lets FAF's Java client start the engine for FAF Develop games (docs/network/LEGACY_GPGNET.md). Put it
// beside the engine (main_x64.exe of an official release) and set the client's Settings > Forged Alliance >
// "Executable decorator" to
//
//	"C:\path\to\scfa-faf-wrap.exe" %s
//
// A FAF Develop game then starts the engine with the client's arguments (GPGNet, the ICE adapter, the replay stream);
// every other game starts FAF's exe as before. The wrapper waits for the game and exits with its code, and the game
// ends with the wrapper. Each start is noted in scfa-faf-wrap.log beside it.
package main

import (
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"time"

	"faf-main/tools/fafwrap"
	"faf-main/tools/procs"
	"faf-main/tools/seat"
)

func main() {
	self, err := os.Executable()
	if err != nil {
		self = os.Args[0]
	}
	plan, err := fafwrap.Decide(os.Args[1:], self, os.Getenv(fafwrap.EngineEnv), takesLegacy)
	logLine(self, plan, err)
	if err != nil {
		fmt.Fprintln(os.Stderr, "scfa-faf-wrap:", err)
		os.Exit(2)
	}
	os.Exit(run(plan))
}

// takesLegacy reads the engine's version resource: ScfaLegacyGpgNet lists the featured mods it takes /gpgnet for.
func takesLegacy(engine, mod string) bool {
	values, err := seat.ExeVersionStrings(engine)
	if err != nil {
		return false
	}
	for _, listed := range strings.Split(values["ScfaLegacyGpgNet"], ",") {
		if strings.EqualFold(strings.TrimSpace(listed), mod) {
			return true
		}
	}
	return false
}

// run starts the game in a kill-on-close job, so closing the wrapper (the client stopping the game) closes it too.
// The game keeps the working folder the client gave the wrapper, as without the wrapper.
func run(plan fafwrap.Plan) int {
	cmd := exec.Command(plan.Exe, plan.Args...)
	cmd.Stdin, cmd.Stdout, cmd.Stderr = os.Stdin, os.Stdout, os.Stderr
	job, jobErr := procs.NewJob()
	if err := cmd.Start(); err != nil {
		fmt.Fprintln(os.Stderr, "scfa-faf-wrap: can't start", plan.Exe+":", err)
		return 2
	}
	if jobErr == nil {
		_ = job.Assign(cmd.Process.Pid)
		defer job.Close()
	}
	err := cmd.Wait()
	var exit *exec.ExitError
	if errors.As(err, &exit) {
		return exit.ExitCode()
	}
	if err != nil {
		return 2
	}
	return 0
}

func logLine(self string, plan fafwrap.Plan, err error) {
	f, openErr := os.OpenFile(filepath.Join(filepath.Dir(self), "scfa-faf-wrap.log"),
		os.O_CREATE|os.O_APPEND|os.O_WRONLY, 0o644)
	if openErr != nil {
		return
	}
	defer f.Close()
	line := time.Now().Format(time.RFC3339) + " "
	if err != nil {
		line += "refused: " + err.Error()
	} else {
		line += plan.Reason + ": " + plan.Exe + " " + strings.Join(redact(plan.Args), " ")
	}
	_, _ = fmt.Fprintln(f, line)
}

// redact leaves out what identifies the player on the log line: the values after /country, /clan and the replay's
// player name stay in the game's own log only.
func redact(args []string) []string {
	out := append([]string(nil), args...)
	for i := 0; i+1 < len(out); i++ {
		switch strings.ToLower(out[i]) {
		case "/country", "/clan", "/savereplay":
			out[i+1] = "<...>"
		}
	}
	return out
}
