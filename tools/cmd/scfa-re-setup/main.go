// scfa-re-setup installs the rebuilt engine from a GitHub release in one step. It finds Forged Alliance
// (FAF's fa_path.lua, Steam, GOG or --fa-dir) and checks that the engine isn't running, downloads the
// release package for this system, checks it against the release's SHA256SUMS.txt, unpacks it where the
// engine runs from and adds a shortcut. Without FAF's client it signs in to FAF and downloads FAF's
// latest game files itself. Windows (x64, x86) and Linux
// (x64). Standard library and x/sys only.
package main

import (
	"bufio"
	"errors"
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"strings"
)

// version is set at build time (-ldflags "-X main.version=<tag>").
var version = "dev"

const usage = `scfa-re-setup: installs the rebuilt Forged Alliance engine from its GitHub releases.

usage: scfa-re-setup [options]

  --check          run the checks only; install nothing
  --version TAG    install this release instead of the latest one (e.g. 2026.11.015)
  --package FILE   install from a package already downloaded (its SHA256SUMS.txt is used when it
                   sits next to it)
  --x86            (Windows) install the 32-bit engine into FAF's bin folder instead
  --faf-data DIR   FAF's data folder (default: C:\ProgramData\FAForever on Windows; on Linux
                   the client's data folder from ~/.faforever/client.prefs, else ~/.faforever)
  --fa-dir DIR     the Forged Alliance folder, when setup doesn't find it in FAF's fa_path.lua,
                   Steam or GOG
  --game-files     sign in to FAF and bring FAF's game files to the latest version even when
                   they're there already
  --no-game-files  never download FAF's game files; they must be there (FAF's client's)
  --dir DIR        install into DIR instead of the default (bin_x64 next to FAF's bin on
                   Windows, ~/.local/share/faf-re/engine on Linux)
  --no-shortcut    don't add a desktop or menu shortcut
  --uninstall      remove what an earlier run installed, and its shortcuts
  -y, --yes        don't ask; on Windows, don't wait for Enter at the end

Used by the game's updater, which starts setup and then quits:

  --wait-pid PID       wait for that process (the game) to end before anything else
  --manifest FILE      the release's release.json; its signature (FILE.sig) must check against the
                       release key, and the package must have the SHA-256 it lists
  --adopt              files the package replaces are an earlier install of the engine: none are
                       kept aside for --uninstall
  --relaunch-file FILE once done (installed or not), start the program FILE names ({program, args}),
                       if FILE exists then
  --result FILE        write the outcome there as JSON ({tag, ok, message})
`

type options struct {
	check       bool
	tag         string
	pkg         string
	x86         bool
	fafData     string
	faDir       string
	gameFiles   bool
	noGameFiles bool
	dir         string
	noShortcut  bool
	uninstall   bool
	yes         bool

	waitPid      int
	manifest     string
	adopt        bool
	relaunchFile string
	resultFile   string
}

func main() {
	var o options
	fs := flag.NewFlagSet("scfa-re-setup", flag.ContinueOnError)
	fs.Usage = func() { fmt.Fprint(os.Stderr, usage) }
	fs.BoolVar(&o.check, "check", false, "")
	fs.StringVar(&o.tag, "version", "", "")
	fs.StringVar(&o.pkg, "package", "", "")
	fs.BoolVar(&o.x86, "x86", false, "")
	fs.StringVar(&o.fafData, "faf-data", "", "")
	fs.StringVar(&o.dir, "dir", "", "")
	fs.StringVar(&o.faDir, "fa-dir", "", "")
	fs.BoolVar(&o.gameFiles, "game-files", false, "")
	fs.BoolVar(&o.noGameFiles, "no-game-files", false, "")
	fs.BoolVar(&o.noShortcut, "no-shortcut", false, "")
	fs.BoolVar(&o.uninstall, "uninstall", false, "")
	fs.BoolVar(&o.yes, "yes", false, "")
	fs.BoolVar(&o.yes, "y", false, "")
	fs.IntVar(&o.waitPid, "wait-pid", 0, "")
	fs.StringVar(&o.manifest, "manifest", "", "")
	fs.BoolVar(&o.adopt, "adopt", false, "")
	fs.StringVar(&o.relaunchFile, "relaunch-file", "", "")
	fs.StringVar(&o.resultFile, "result", "", "")
	if err := fs.Parse(os.Args[1:]); err != nil {
		if errors.Is(err, flag.ErrHelp) {
			os.Exit(0)
		}
		os.Exit(2)
	}
	if fs.NArg() > 0 {
		fmt.Fprintf(os.Stderr, "unexpected argument %q\n\n%s", fs.Arg(0), usage)
		os.Exit(2)
	}
	code := runUpdate(o)
	if !o.yes {
		pauseIfOwnConsole()
	}
	os.Exit(code)
}

func run(o options) int {
	fmt.Printf("scfa-re setup %s\n\n", version)
	sys, err := newSystem(o)
	if err != nil {
		fmt.Fprintln(os.Stderr, "error:", err)
		return 1
	}
	if o.faDir != "" {
		if sys.faDir, err = filepath.Abs(o.faDir); err != nil {
			fmt.Fprintln(os.Stderr, "error:", err)
			return 1
		}
	}
	// The game's updater runs setup with no one at the console: FAF's sign-in waits for a person.
	sys.noGameFiles = o.noGameFiles || o.manifest != "" || o.waitPid != 0
	if o.uninstall {
		if err := uninstall(sys, o); err != nil {
			fmt.Fprintln(os.Stderr, "error:", err)
			return 1
		}
		return 0
	}

	fmt.Println("Checking this computer:")
	results := runChecks(sys)
	failed := printChecks(results)
	if failed > 0 {
		fmt.Printf("\n%d check(s) failed; nothing was installed. Fix the ones marked [!!] and run setup again.\n", failed)
		failure = fmt.Sprintf("%d of setup's checks failed", failed)
		for _, r := range results {
			if !r.ok && !r.warn {
				failure += ": " + r.name + " (" + r.detail + ")"
				break
			}
		}
		return 1
	}
	if o.check {
		fmt.Println("\nAll checks passed. Run setup without --check to install.")
		return 0
	}

	pkg, err := resolvePackage(sys, o)
	if err == nil && o.manifest != "" {
		err = applyManifest(pkg, o.manifest)
	}
	if err != nil {
		fail(err)
		return 1
	}
	installedTag = pkg.tag
	engine := true
	if m, err := readManifest(sys.installDir); err == nil && m.Version == pkg.tag && !o.yes {
		engine = ask(fmt.Sprintf("\n%s is already installed in %s. Install it again?", pkg.tag, sys.installDir), false)
	} else if !o.yes {
		if !ask(fmt.Sprintf("\nInstall %s into %s?", pkg.tag, sys.installDir), true) {
			fmt.Println("Nothing was installed.")
			return 0
		}
	}

	// FAF's game files first: without them the engine can't start, and a declined sign-in changes nothing else.
	if err := gameFilesStep(sys, o.gameFiles); err != nil {
		fail(err)
		fmt.Fprintln(os.Stderr, "The engine was not installed; run setup again to retry.")
		return 1
	}
	if !engine {
		// The install stays; a faf-uid an older setup put beside it goes.
		if m, err := readManifest(sys.installDir); err == nil {
			if kept := dropRetiredUid(sys.installDir, m.Extras); len(kept) != len(m.Extras) {
				m.Extras = kept
				if err := writeManifest(sys.installDir, m); err != nil {
					fmt.Printf("  %s could not be updated: %v\n", manifestName, err)
				}
			}
		}
		return 0
	}

	if err := install(sys, o, pkg); err != nil {
		fail(err)
		fmt.Fprintln(os.Stderr, "The previous install, if there was one, was left as it was.")
		return 1
	}
	return 0
}

// ask prints a yes/no question and reads the answer; Enter takes the default.
func ask(question string, def bool) bool {
	hint := " [Y/n] "
	if !def {
		hint = " [y/N] "
	}
	fmt.Print(question + hint)
	line, err := bufio.NewReader(os.Stdin).ReadString('\n')
	if err != nil && line == "" {
		fmt.Println()
		return def
	}
	switch strings.ToLower(strings.TrimSpace(line)) {
	case "":
		return def
	case "y", "yes":
		return true
	default:
		return false
	}
}
