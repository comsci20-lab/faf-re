package launcher

import (
	"fmt"
	"os"
	"path/filepath"
	"regexp"
	"strings"

	"faf-main/tools/handoff"
	"faf-main/tools/journal"
	"faf-main/tools/relay"
	"faf-main/tools/seat"
)

// Games of our engine have no GPGNet (docs/network/LAUNCHER_HANDOFF.md): a seat hands each one over (seat.Handoff) and the
// run serves a stand-in FAF lobby they sign in to. The original exe, fakegame and builds of ours from before the
// handoff keep GPGNet. This file decides which player is which and what a run with games of ours can do.

// exeOf is the exe a player's game runs.
func (l *Launcher) exeOf(pc PlayerConfig) string {
	if pc.Exe != "" {
		return pc.Exe
	}
	return l.cfg.Game.Exe
}

// launchOf is how a player's game is started, and why.
func (l *Launcher) launchOf(pc PlayerConfig) (launch, why string) {
	switch {
	case pc.Launch != "":
		return pc.Launch, "the player's launch"
	case l.cfg.Game.Launch != "":
		return l.cfg.Game.Launch, "game.launch"
	}
	exe := l.exeOf(pc)
	launch, err := seat.ExeLaunch(exe)
	if err != nil {
		return seat.LaunchGpgNet, "its version resource can't be read (" + err.Error() + "); set launch: handoff for a game of ours"
	}
	if launch == seat.LaunchHandoff {
		return launch, "its version resource says ScfaOutsideLaunch handoff-signed"
	}
	return launch, "its version resource names no handoff"
}

// initMod reads the featured mod from an init file's name (OnlineLauncher.cpp LoadedFeaturedMod): init_<mod>.lua.
var initMod = regexp.MustCompile(`(?i)^init_(.+)\.lua$`)

// resolveLaunches decides every player's launch and checks that the run can start its games of ours.
func (l *Launcher) resolveLaunches() error {
	var ours, gpg []int
	for _, uid := range l.order {
		p := l.players[uid]
		launch, why := l.launchOf(p.Cfg)
		p.handoff = launch == seat.LaunchHandoff
		if p.handoff {
			ours = append(ours, uid)
			l.j.Note(journal.Note, uid, fmt.Sprintf("player %d: our engine, started by a handoff (%s)", uid, why), nil)
		} else {
			gpg = append(gpg, uid)
			l.j.Note(journal.Note, uid, fmt.Sprintf("player %d: started with /gpgnet (%s)", uid, why), nil)
		}
	}
	if len(ours) == 0 {
		return nil
	}
	c := l.cfg
	if c.Hub != "" {
		return fmt.Errorf("players %v run our engine, started by a handoff: a run with them stays on this machine, "+
			"without a hub (the stand-in lobby is on 127.0.0.1)", ours)
	}
	switch c.Mode {
	case ModeICE, ModeServer:
		return fmt.Errorf("mode %s starts every game with /gpgnet, which our engine doesn't have (players %v); "+
			"use mode direct, relay or contract with adapter native for them", c.Mode, ours)
	case ModeDirect, ModeRelay:
		if len(gpg) > 0 {
			return fmt.Errorf("mode %s: players %v run our engine, which links its peers over ICE itself (a handed-over "+
				"game always runs native links), and players %v speak GPGNet with plain UDP links; the two can't link. "+
				"Use mode contract with adapter jar for the GPGNet players and adapter native for ours", c.Mode, ours, gpg)
		}
	}
	if m := initMod.FindStringSubmatch(filepath.Base(c.Game.Init)); m == nil {
		// An init file that names no featured mod (init.lua) is FAF's own: the handoff says so (intent files), as
		// FAF's client does for its init.lua.
		l.handoffFiles = "faf"
		l.j.Note(journal.Note, 0, fmt.Sprintf("init file %s names no featured mod: handing over files faf",
			filepath.Base(c.Game.Init)), nil)
	}
	for _, uid := range ours {
		p := l.players[uid]
		if p.Cfg.Agent != "" {
			return fmt.Errorf("player %d runs our engine, started by a handoff, which needs the run's stand-in lobby "+
				"on this machine; it can't run on agent %q", uid, p.Cfg.Agent)
		}
		if c.Mode == ModeContract {
			choice := p.Cfg.Adapter
			if choice == "" {
				choice = c.Contract.Adapter
			}
			if !strings.EqualFold(choice, "native") {
				return fmt.Errorf("player %d runs our engine by a handoff, which can't sit behind an ICE adapter "+
					"(adapter %q); use adapter: native for it, or launch: gpgnet with init_fafdevelop.lua for the legacy "+
					"launch (docs/network/LEGACY_GPGNET.md)", uid, choice)
			}
		}
	}
	host := c.HostUID
	if host == 0 {
		host = l.order[0]
	}
	if l.players[host] == nil {
		return fmt.Errorf("the host, player %d, is not a player of the run", host)
	}
	l.plannedHost = host
	return nil
}

// openLobby starts the run's stand-in lobby for its games of ours, after the run's services.
func (l *Launcher) openLobby() error {
	lobby, err := handoff.NewLobby(handoff.LobbyOptions{
		FirstGameUID: int(l.cfg.GameID),
		IceElsewhere: func(from, to int, text string) bool {
			return l.contractBus != nil && l.contractBus.Deliver(from, to, text)
		},
		Log: func(text string) { l.j.Note(journal.LobbyEvent, 0, text, nil) },
	})
	if err != nil {
		return err
	}
	l.lobby = lobby
	host := l.players[l.plannedHost]
	if !host.handoff {
		// A host behind FAF's ICE adapter isn't in the stand-in lobby: its game is listed there for ours to join.
		mod := l.handoffFiles
		if named := initMod.FindStringSubmatch(filepath.Base(l.cfg.Game.Init)); named != nil {
			mod = named[1]
		}
		lobby.OpenGame(int(l.cfg.GameID), l.gameTitle(), mod, l.cfg.Map, host.Cfg.Name)
	}
	l.j.Note(journal.Note, 0, "stand-in FAF lobby for games of ours at "+lobby.WebSocketURL()+
		fmt.Sprintf(", game %d hosted by player %d", l.cfg.GameID, l.plannedHost), nil)
	return nil
}

func (l *Launcher) gameTitle() string { return "mpemu " + l.cfg.RunID }

// startShaping makes every game and adapter this process starts shape its netlink links' own sends
// (SCFA_NETLINK_TEST_SHAPING), for link steps where no relay stands between the games.
func (l *Launcher) startShaping() error {
	dir := l.cfg.RunDir
	if dir == "" {
		dir = os.TempDir()
	}
	l.shapingFile = filepath.Join(dir, "link-shaping.txt")
	if err := writeShaping(l.shapingFile, relay.Impairment{}); err != nil {
		return err
	}
	_ = os.Setenv("SCFA_NETLINK_TEST_SHAPING", l.shapingFile)
	l.j.Note(journal.Note, 0, "link steps shape every netlink link's sends: "+l.shapingFile, nil)
	return nil
}

// handoffConfig is a game of ours in seatConfig: native links with the ICE servers its mode gives, and the handoff.
func (l *Launcher) handoffConfig(sc *seat.Config, pc PlayerConfig) {
	if l.cfg.Mode == ModeContract {
		sc.Native = l.nativeFor(pc)
	} else {
		// Direct and relay: host candidates only, as the games meet on this machine.
		sc.Native = &seat.Native{Bind: l.cfg.Contract.NativeBind, IceServers: []map[string]any{}}
	}
	sc.Handoff = &seat.Handoff{Lobby: l.lobby, Host: pc.UID == l.plannedHost, GameUID: int(l.cfg.GameID),
		Title: l.gameTitle(), Map: l.cfg.Map, Files: l.handoffFiles}
}

// TakesHandoff reports whether the player's game is ours, started by a handoff.
func (l *Launcher) TakesHandoff(uid int) bool {
	p := l.players[uid]
	return p != nil && p.handoff
}

// PlannedHost is the player the games of ours were told hosts; 0 in a run without them.
func (l *Launcher) PlannedHost() int { return l.plannedHost }
