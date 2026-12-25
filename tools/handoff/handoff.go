// Package handoff is how the multiplayer test rig starts games of our engine, which has no GPGNet: the
// launcher's side of the engine's handoff (docs/network/LAUNCHER_HANDOFF.md, src/online/LauncherHandoff.h) and a
// stand-in FAF lobby server on 127.0.0.1 (lobby.go) that the handed-over games sign in to.
//
// A seat serves one Channel, starts the game with Channel.Args (`/scfahandoff 127.0.0.1:<port> <nonce>`) and the
// Lobby's Env, and answers the game's hello with a token the Lobby issued and what to do: host the run's game or
// join it. The game then signs in to the Lobby itself and runs its lobby and every peer link on its own network;
// FAF's game messages (GameState, JoinGame, ConnectToPeer, IceMsg, ...) pass on its lobby connection as
// {"command", "target": "game", "args"}.
package handoff

import (
	"bufio"
	"crypto/rand"
	"crypto/subtle"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"net"
	"strconv"
	"strings"
	"sync"
	"time"
)

// Intent is what the launcher hands the game to do (LauncherHandoff.h HandoffIntent).
type Intent struct {
	Kind       string `json:"kind"` // "join", "host" or "queue"
	Game       string `json:"game,omitempty"`
	Password   string `json:"password,omitempty"`
	Title      string `json:"title,omitempty"`
	Map        string `json:"map,omitempty"`
	Mod        string `json:"mod,omitempty"` // empty: the featured mod the game was started on
	Visibility string `json:"visibility,omitempty"`
	Queue      string `json:"queue,omitempty"`
	// Files is the featured mod whose files the game was started on, for an init file that doesn't name it
	// (init.lua); empty when it is init_<mod>.lua (docs/network/LAUNCHER_HANDOFF.md).
	Files string `json:"files,omitempty"`
}

// HostIntent hosts a game titled title on the map folder mapName, on the featured mod the game runs.
func HostIntent(title, mapName string) Intent {
	return Intent{Kind: "host", Title: title, Map: mapName, Visibility: "public"}
}

// JoinIntent joins the game the lobby lists as uid.
func JoinIntent(uid int) Intent { return Intent{Kind: "join", Game: strconv.Itoa(uid)} }

// Check refuses what the engine refuses (LauncherHandoff.cpp ParseHandoffWelcome), so the rig never hands over an
// intent that makes the game quit at once.
func (i Intent) Check() error {
	switch i.Kind {
	case "join":
		if i.Game == "" || strings.Trim(i.Game, "0123456789") != "" {
			return fmt.Errorf("a join needs the game's uid in digits, not %q", i.Game)
		}
	case "host":
		if i.Title == "" || i.Map == "" {
			return errors.New("a game to host needs a title and a map")
		}
		if i.Visibility != "" && i.Visibility != "public" && i.Visibility != "friends" {
			return fmt.Errorf("visibility %q: want public or friends", i.Visibility)
		}
	case "queue":
		if i.Queue == "" {
			return errors.New("a matchmaker search needs the queue's name")
		}
	default:
		return fmt.Errorf("intent kind %q: want join, host or queue", i.Kind)
	}
	return nil
}

// Options configure one Channel.
type Options struct {
	Intent Intent
	// Token gives the token for the welcome and a fresh one for each {"want": "token"}.
	Token func() string
	// Hello is called once the game's hello passed (its build's version).
	Hello func(version string)
	// State is each {"state", "detail"} the game reports.
	State func(state, detail string)
	// Refused is a connection turned away: not from 127.0.0.1, no hello, or the wrong nonce.
	Refused func(remote, why string)
	// Closed is called once when the accepted game's connection ends.
	Closed func(err error)
}

// helloTimeout is how long a connection may take to say hello before it is turned away.
const helloTimeout = 15 * time.Second

// maxLine is the engine's own limit on one line of the protocol (LauncherHandoff.cpp kMaxLine).
const maxLine = 64 * 1024

// Channel is the launcher's side of one game's handoff: it listens on 127.0.0.1, takes the one connection that
// says hello with its nonce, and keeps it until the game quits.
type Channel struct {
	ln    net.Listener
	nonce string
	opts  Options

	mu        sync.Mutex
	conn      net.Conn
	taken     bool
	connected bool
	closed    bool
	wmu       sync.Mutex
}

// Listen opens a Channel on a free port of 127.0.0.1 with a new random nonce.
func Listen(opts Options) (*Channel, error) {
	if err := opts.Intent.Check(); err != nil {
		return nil, err
	}
	if opts.Token == nil {
		return nil, errors.New("a handoff needs a token source")
	}
	raw := make([]byte, 16)
	if _, err := rand.Read(raw); err != nil {
		return nil, err
	}
	ln, err := net.Listen("tcp4", "127.0.0.1:0")
	if err != nil {
		return nil, err
	}
	c := &Channel{ln: ln, nonce: hex.EncodeToString(raw), opts: opts}
	go c.serve()
	return c, nil
}

// Address is where the game connects: 127.0.0.1:<port>.
func (c *Channel) Address() string { return c.ln.Addr().String() }

// Port is the channel's port.
func (c *Channel) Port() int { return c.ln.Addr().(*net.TCPAddr).Port }

// Nonce is the one-time value the game must say hello with.
func (c *Channel) Nonce() string { return c.nonce }

// Args are the game's switches for this channel.
func (c *Channel) Args() []string { return []string{"/scfahandoff", c.Address(), c.nonce} }

// Connected reports whether a game took the handoff and is still connected.
func (c *Channel) Connected() bool {
	c.mu.Lock()
	defer c.mu.Unlock()
	return c.connected
}

// Close stops listening and closes the game's connection.
func (c *Channel) Close() {
	c.mu.Lock()
	c.closed = true
	conn := c.conn
	c.mu.Unlock()
	_ = c.ln.Close()
	if conn != nil {
		_ = conn.Close()
	}
}

func (c *Channel) serve() {
	for {
		conn, err := c.ln.Accept()
		if err != nil {
			return
		}
		c.mu.Lock()
		busy := c.taken || c.closed
		c.mu.Unlock()
		if busy {
			c.refuse(conn, false, "the handoff was already taken")
			continue
		}
		go c.handle(conn)
	}
}

func (c *Channel) refuse(conn net.Conn, tell bool, why string) {
	if tell {
		_ = c.write(conn, map[string]any{"refused": why})
	}
	if c.opts.Refused != nil {
		c.opts.Refused(conn.RemoteAddr().String(), why)
	}
	_ = conn.Close()
}

func (c *Channel) write(conn net.Conn, message any) error {
	b, err := json.Marshal(message)
	if err != nil {
		return err
	}
	c.wmu.Lock()
	defer c.wmu.Unlock()
	_ = conn.SetWriteDeadline(time.Now().Add(5 * time.Second))
	_, err = conn.Write(append(b, '\n'))
	return err
}

// hello is the game's first line.
type hello struct {
	Hello   *int   `json:"hello"`
	Nonce   string `json:"nonce"`
	Version string `json:"version"`
}

// fromGame is any later line.
type fromGame struct {
	Want   string `json:"want"`
	State  string `json:"state"`
	Detail string `json:"detail"`
}

func (c *Channel) handle(conn net.Conn) {
	if addr, ok := conn.RemoteAddr().(*net.TCPAddr); !ok || !addr.IP.Equal(net.IPv4(127, 0, 0, 1)) {
		c.refuse(conn, false, "not from 127.0.0.1")
		return
	}
	sc := bufio.NewScanner(conn)
	sc.Buffer(make([]byte, 4096), maxLine)
	_ = conn.SetReadDeadline(time.Now().Add(helloTimeout))
	if !sc.Scan() {
		c.refuse(conn, false, "no hello in time")
		return
	}
	var h hello
	if err := json.Unmarshal(sc.Bytes(), &h); err != nil || h.Hello == nil || *h.Hello != 1 {
		c.refuse(conn, true, "the first line is not a hello")
		return
	}
	if subtle.ConstantTimeCompare([]byte(h.Nonce), []byte(c.nonce)) != 1 {
		c.refuse(conn, true, "wrong nonce")
		return
	}
	c.mu.Lock()
	if c.taken || c.closed {
		c.mu.Unlock()
		c.refuse(conn, true, "the handoff was already taken")
		return
	}
	c.taken, c.connected, c.conn = true, true, conn
	c.mu.Unlock()
	_ = c.ln.Close() // one game per handoff

	err := c.write(conn, map[string]any{"token": c.opts.Token(), "intent": c.opts.Intent})
	if err == nil && c.opts.Hello != nil {
		c.opts.Hello(h.Version)
	}
	_ = conn.SetReadDeadline(time.Time{})
	for err == nil && sc.Scan() {
		var m fromGame
		if json.Unmarshal(sc.Bytes(), &m) != nil {
			continue
		}
		switch {
		case m.Want == "token":
			err = c.write(conn, map[string]any{"token": c.opts.Token()})
		case m.State != "" && c.opts.State != nil:
			c.opts.State(m.State, m.Detail)
		}
	}
	if err == nil {
		err = sc.Err()
	}
	c.mu.Lock()
	c.connected = false
	c.mu.Unlock()
	_ = conn.Close()
	if c.opts.Closed != nil {
		c.opts.Closed(err)
	}
}
