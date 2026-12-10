package seat

import (
	"context"
	"encoding/json"
	"errors"
	"strings"
	"sync"
	"testing"
	"time"

	"faf-main/tools/gpgnet"
	"faf-main/tools/handoff"
	"faf-main/tools/journal"
)

// adapterSeat stands in for a seat behind FAF's ICE adapter on the run's IceMsg bus.
type adapterSeat struct {
	mu  sync.Mutex
	got []string
}

func (a *adapterSeat) iceMsg(from int, msg any) bool {
	a.mu.Lock()
	defer a.mu.Unlock()
	a.got = append(a.got, strings.Join([]string{string(rune('0' + from)), msg.(string)}, ":"))
	return true
}

func (a *adapterSeat) list() []string {
	a.mu.Lock()
	defer a.mu.Unlock()
	return append([]string(nil), a.got...)
}

// A handed-over game beside a seat behind an adapter (contract mode, the original exe on FAF's jar): the adapter's
// signalling reaches the game as IceMsg [sender, text] on its lobby connection, and the game's IceMsg for the adapter
// seat leaves the lobby through the bus. The seat itself sends nothing before it started, and refuses a rejoin.
func TestHandoffSeatBesideAnAdapterSeat(t *testing.T) {
	bus := NewContractBus()
	lobby, err := handoff.NewLobby(handoff.LobbyOptions{FirstGameUID: 100,
		IceElsewhere: func(from, to int, text string) bool { return bus.Deliver(from, to, text) }})
	if err != nil {
		t.Fatal(err)
	}
	defer lobby.Close()
	adapter := &adapterSeat{}
	bus.add(2, adapter)

	rec := &recorder{}
	s, err := New(Config{UID: 1, Name: "Ours", Window: Window{Width: 1920, Height: 1080}, RunDir: t.TempDir(),
		Exe: "game.exe", Init: "init_faf.lua", Prefs: PrefsShared,
		Native:  &Native{Bus: bus, IceServers: []map[string]any{{"urls": "turn:127.0.0.1:3478"}}},
		Handoff: &Handoff{Lobby: lobby, Host: true, Title: "t", Map: "SCMP_009"}}, nil, rec.add)
	if err != nil {
		t.Fatal(err)
	}
	defer s.Close()
	if err := s.Send(gpgnet.New("HostGame", "SCMP_009")); err == nil {
		t.Fatal("a send before the start went out")
	}
	if err := s.Start(context.Background()); err != nil {
		t.Fatal(err)
	}
	s.mu.Lock()
	ch := s.channel
	s.mu.Unlock()
	game, err := handoff.ConnectHandoff(ch.Address(), ch.Nonce())
	if err != nil {
		t.Fatal(err)
	}
	defer game.Close()
	if game.Intent.Kind != "host" || game.Intent.Map != "SCMP_009" {
		t.Fatalf("intent %+v", game.Intent)
	}
	if err := game.SignIn(lobby.WebSocketURL()); err != nil {
		t.Fatal(err)
	}
	if snap := s.Snapshot(); !snap.Handoff || !snap.Connected || snap.GpgPort != ch.Port() {
		t.Fatalf("snapshot %+v", snap)
	}

	// The adapter seat's onIceMsg, through the bus, to the game.
	if !bus.deliver(2, 1, `{"candidate":"x"}`) {
		t.Fatal("not delivered to the handed-over game")
	}
	ice, err := game.NextGame(5*time.Second, "IceMsg")
	if err != nil {
		t.Fatal(err)
	}
	args := ice["args"].([]any)
	if n, _ := args[0].(json.Number).Int64(); n != 2 || args[1] != `{"candidate":"x"}` {
		t.Fatalf("IceMsg %v", args)
	}
	// The game's IceMsg for the adapter seat.
	if err := game.SendGame("IceMsg", 2, "answer"); err != nil {
		t.Fatal(err)
	}
	waitUntil(t, func() bool { return len(adapter.list()) == 1 })
	if got := adapter.list()[0]; got != "1:answer" {
		t.Fatalf("the adapter seat got %q", got)
	}

	// What went to the game and came from it is journaled as GPGNet traffic, the ICE session's servers are the seat's.
	waitUntil(t, func() bool {
		for _, r := range rec.all() {
			if r.Kind == journal.GpgIn && r.Command == "IceMsg" {
				return true
			}
		}
		return false
	})
	var out bool
	for _, r := range rec.all() {
		if r.Kind == journal.GpgOut && r.Command == "IceMsg" && r.Args[0] == int32(2) {
			out = true
		}
	}
	if !out {
		t.Fatal("the relayed IceMsg to the game wasn't journaled")
	}
	if err := s.Rejoin("2=0", 1, 0, true); !errors.Is(err, ErrHandoffRejoin) {
		t.Fatalf("rejoin: %v", err)
	}
	if err := s.RejoinNative("2=0", 1, 0); !errors.Is(err, ErrHandoffRejoin) {
		t.Fatalf("native rejoin: %v", err)
	}
}

func waitUntil(t *testing.T, cond func() bool) {
	t.Helper()
	for deadline := time.Now().Add(5 * time.Second); time.Now().Before(deadline); time.Sleep(10 * time.Millisecond) {
		if cond() {
			return
		}
	}
	t.Fatal("timed out")
}
