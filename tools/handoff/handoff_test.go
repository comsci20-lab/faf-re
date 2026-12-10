package handoff

import (
	"strings"
	"sync"
	"testing"
	"time"
)

// events collects a channel's callbacks.
type events struct {
	mu      sync.Mutex
	hello   []string
	states  []string
	refused []string
	closed  chan struct{}
}

func newEvents() *events { return &events{closed: make(chan struct{})} }

func (e *events) options(intent Intent, tokens ...string) Options {
	n := 0
	return Options{
		Intent: intent,
		Token: func() string {
			e.mu.Lock()
			defer e.mu.Unlock()
			t := tokens[n%len(tokens)]
			n++
			return t
		},
		Hello: func(v string) { e.mu.Lock(); e.hello = append(e.hello, v); e.mu.Unlock() },
		State: func(s, d string) { e.mu.Lock(); e.states = append(e.states, s+":"+d); e.mu.Unlock() },
		Refused: func(_, why string) {
			e.mu.Lock()
			e.refused = append(e.refused, why)
			e.mu.Unlock()
		},
		Closed: func(error) { close(e.closed) },
	}
}

func (e *events) list(which *[]string) []string {
	e.mu.Lock()
	defer e.mu.Unlock()
	return append([]string(nil), *which...)
}

// waitFor polls until cond holds, for callbacks that run on the channel's goroutine.
func waitFor(t *testing.T, what string, cond func() bool) {
	t.Helper()
	for deadline := time.Now().Add(5 * time.Second); time.Now().Before(deadline); time.Sleep(10 * time.Millisecond) {
		if cond() {
			return
		}
	}
	t.Fatalf("timed out waiting for %s", what)
}

// The game's hello with the right nonce gets the token and the intent; a want gets a fresh token; states reach the
// rig; the end of the connection is seen.
func TestHandoffWelcomeTokenStates(t *testing.T) {
	ev := newEvents()
	ch, err := Listen(ev.options(HostIntent("mpemu run", "SCMP_009"), "token-one", "token-two"))
	if err != nil {
		t.Fatal(err)
	}
	defer ch.Close()
	args := ch.Args()
	if len(args) != 3 || args[0] != "/scfahandoff" || !strings.HasPrefix(args[1], "127.0.0.1:") || args[2] != ch.Nonce() {
		t.Fatalf("switches %v", args)
	}
	if len(ch.Nonce()) < 32 {
		t.Fatalf("nonce %q is too short to be one-time", ch.Nonce())
	}

	game, err := ConnectHandoff(ch.Address(), ch.Nonce())
	if err != nil {
		t.Fatal(err)
	}
	defer game.Close()
	if game.Token != "token-one" {
		t.Fatalf("token %q", game.Token)
	}
	if game.Intent.Kind != "host" || game.Intent.Title != "mpemu run" || game.Intent.Map != "SCMP_009" ||
		game.Intent.Visibility != "public" || game.Intent.Mod != "" {
		t.Fatalf("intent %+v", game.Intent)
	}
	waitFor(t, "hello", func() bool { return len(ev.list(&ev.hello)) == 1 })
	if !ch.Connected() {
		t.Fatal("not connected after the welcome")
	}

	fresh, err := game.FreshToken()
	if err != nil || fresh != "token-two" {
		t.Fatalf("fresh token %q, %v", fresh, err)
	}
	if err := game.Report("signed_in", "Host"); err != nil {
		t.Fatal(err)
	}
	if err := game.Report("lobby", "100"); err != nil {
		t.Fatal(err)
	}
	waitFor(t, "states", func() bool { return len(ev.list(&ev.states)) == 2 })
	if got := ev.list(&ev.states); got[0] != "signed_in:Host" || got[1] != "lobby:100" {
		t.Fatalf("states %v", got)
	}

	game.Close()
	select {
	case <-ev.closed:
	case <-time.After(5 * time.Second):
		t.Fatal("the end of the game's connection wasn't seen")
	}
	if ch.Connected() {
		t.Fatal("still connected after the game quit")
	}
}

// A wrong nonce is answered with a refusal and the connection closed; the right one still gets the handoff after.
func TestHandoffWrongNonceRefused(t *testing.T) {
	ev := newEvents()
	ch, err := Listen(ev.options(JoinIntent(100), "token"))
	if err != nil {
		t.Fatal(err)
	}
	defer ch.Close()
	if _, err := ConnectHandoff(ch.Address(), "not-the-nonce"); err == nil || !strings.Contains(err.Error(), "wrong nonce") {
		t.Fatalf("a wrong nonce got %v", err)
	}
	waitFor(t, "refusal", func() bool { return len(ev.list(&ev.refused)) == 1 })
	if ch.Connected() {
		t.Fatal("a refused game counts as connected")
	}
	game, err := ConnectHandoff(ch.Address(), ch.Nonce())
	if err != nil {
		t.Fatal(err)
	}
	defer game.Close()
	if game.Intent.Kind != "join" || game.Intent.Game != "100" {
		t.Fatalf("intent %+v", game.Intent)
	}
	// One game per handoff: the channel stops listening once it is taken.
	if again, err := ConnectHandoff(ch.Address(), ch.Nonce()); err == nil {
		again.Close()
		t.Fatal("a second game took the same handoff")
	}
}

// The rig never hands over an intent the engine refuses (ParseHandoffWelcome).
func TestIntentCheck(t *testing.T) {
	good := []Intent{HostIntent("t", "SCMP_009"), JoinIntent(100), {Kind: "queue", Queue: "ladder1v1"},
		{Kind: "host", Title: "t", Map: "m", Visibility: "friends"}}
	for _, i := range good {
		if err := i.Check(); err != nil {
			t.Errorf("%+v refused: %v", i, err)
		}
	}
	bad := []Intent{{Kind: "join", Game: "abc"}, {Kind: "join"}, {Kind: "host", Title: "t"}, {Kind: "host", Map: "m"},
		{Kind: "host", Title: "t", Map: "m", Visibility: "secret"}, {Kind: "queue"}, {Kind: "watch"}}
	for _, i := range bad {
		if err := i.Check(); err == nil {
			t.Errorf("%+v accepted", i)
		}
	}
	if _, err := Listen(Options{Intent: Intent{Kind: "join"}, Token: func() string { return "t" }}); err == nil {
		t.Error("Listen took an intent the engine refuses")
	}
	if _, err := Listen(Options{Intent: JoinIntent(1)}); err == nil {
		t.Error("Listen took no token source")
	}
}
