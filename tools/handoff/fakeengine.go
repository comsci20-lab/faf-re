package handoff

import (
	"bufio"
	"bytes"
	"encoding/json"
	"errors"
	"fmt"
	"net"
	"sync"
	"time"
)

// FakeEngine is a Go stand-in for the engine's side of a handoff, for tests here and in tools/seat; it never starts
// a real game. It plays LauncherHandoff.cpp (hello, welcome, want token, states), FafServerSession.cpp (ask_session,
// auth, welcome, game_host, game_join) and GameLink.cpp (target-game messages) as the engine does.
type FakeEngine struct {
	Token  string
	Intent Intent

	hand  net.Conn
	handR *bufio.Scanner

	ws      *Conn
	ID      int
	Login   string
	msgs    chan map[string]any
	mu      sync.Mutex
	pending []map[string]any
}

// NewFakeEngine is a stand-in game with a token of its own and no handoff, for the lobby's tests.
func NewFakeEngine(token string) *FakeEngine {
	return &FakeEngine{Token: token, msgs: make(chan map[string]any, 256)}
}

// ConnectHandoff connects to a launcher's handoff at address, says hello with nonce and reads the welcome.
func ConnectHandoff(address, nonce string) (*FakeEngine, error) {
	conn, err := net.DialTimeout("tcp", address, 5*time.Second)
	if err != nil {
		return nil, err
	}
	e := NewFakeEngine("")
	e.hand, e.handR = conn, bufio.NewScanner(conn)
	e.handR.Buffer(make([]byte, 4096), maxLine)
	if err := e.handSend(map[string]any{"hello": 1, "nonce": nonce, "version": "fake-engine"}); err != nil {
		conn.Close()
		return nil, err
	}
	welcome, err := e.handRead(5 * time.Second)
	if err != nil {
		conn.Close()
		return nil, err
	}
	if why, ok := welcome["refused"].(string); ok {
		conn.Close()
		return nil, fmt.Errorf("refused: %s", why)
	}
	e.Token, _ = welcome["token"].(string)
	raw, _ := json.Marshal(welcome["intent"])
	_ = json.Unmarshal(raw, &e.Intent)
	if e.Token == "" {
		conn.Close()
		return nil, errors.New("the welcome has no token")
	}
	return e, nil
}

func (e *FakeEngine) handSend(m map[string]any) error {
	if e.hand == nil {
		return errors.New("no handoff")
	}
	b, _ := json.Marshal(m)
	_, err := e.hand.Write(append(b, '\n'))
	return err
}

func (e *FakeEngine) handRead(d time.Duration) (map[string]any, error) {
	_ = e.hand.SetReadDeadline(time.Now().Add(d))
	if !e.handR.Scan() {
		if err := e.handR.Err(); err != nil {
			return nil, err
		}
		return nil, errors.New("the launcher closed the handoff")
	}
	var m map[string]any
	if err := json.Unmarshal(e.handR.Bytes(), &m); err != nil {
		return nil, err
	}
	return m, nil
}

// FreshToken asks the launcher for a new token, as the engine does 45 minutes after the last.
func (e *FakeEngine) FreshToken() (string, error) {
	if err := e.handSend(map[string]any{"want": "token"}); err != nil {
		return "", err
	}
	m, err := e.handRead(5 * time.Second)
	if err != nil {
		return "", err
	}
	token, _ := m["token"].(string)
	if token == "" {
		return "", errors.New("no token in the answer")
	}
	e.Token = token
	return token, nil
}

// Report tells the launcher how far the game got.
func (e *FakeEngine) Report(state, detail string) error {
	return e.handSend(map[string]any{"state": state, "detail": detail})
}

// SignIn opens the lobby connection at wsURL and signs in with the token, as FafServerSession does.
func (e *FakeEngine) SignIn(wsURL string) error {
	ws, err := Dial(wsURL, 5*time.Second)
	if err != nil {
		return err
	}
	e.ws = ws
	go e.readLobby()
	if err := e.Send(map[string]any{"command": "ask_session", "version": "fake", "user_agent": "scfa-re-client"}); err != nil {
		return err
	}
	session, err := e.Next(5*time.Second, func(m map[string]any) bool { return m["command"] == "session" })
	if err != nil {
		return err
	}
	if err := e.Send(map[string]any{"command": "auth", "token": e.Token, "unique_id": "fake-uid",
		"session": session["session"]}); err != nil {
		return err
	}
	welcome, err := e.Next(5*time.Second, func(m map[string]any) bool {
		return m["command"] == "welcome" || m["command"] == "authentication_failed"
	})
	if err != nil {
		return err
	}
	if welcome["command"] != "welcome" {
		return fmt.Errorf("sign-in refused: %v", welcome["text"])
	}
	me, _ := welcome["me"].(map[string]any)
	e.Login, _ = me["login"].(string)
	if n, ok := me["id"].(json.Number); ok {
		id, _ := n.Int64()
		e.ID = int(id)
	}
	return nil
}

func (e *FakeEngine) readLobby() {
	var buffer []byte
	for {
		_, data, err := e.ws.ReadMessage()
		if err != nil {
			close(e.msgs)
			return
		}
		buffer = append(buffer, data...)
		for {
			end := bytes.IndexByte(buffer, '\n')
			if end < 0 {
				break
			}
			d := json.NewDecoder(bytes.NewReader(buffer[:end]))
			d.UseNumber()
			buffer = buffer[end+1:]
			var m map[string]any
			if d.Decode(&m) == nil {
				e.msgs <- m
			}
		}
	}
}

// Send writes one lobby command.
func (e *FakeEngine) Send(m map[string]any) error {
	b, _ := json.Marshal(m)
	return e.ws.WriteText(string(b) + "\n")
}

// SendGame writes one game message to the lobby, as GameLink.cpp LinkToLobby does.
func (e *FakeEngine) SendGame(command string, args ...any) error {
	if args == nil {
		args = []any{}
	}
	return e.Send(map[string]any{"command": command, "target": "game", "args": args})
}

// Next is the next lobby message that matches (others seen on the way are kept for later calls).
func (e *FakeEngine) Next(d time.Duration, match func(map[string]any) bool) (map[string]any, error) {
	e.mu.Lock()
	for i, m := range e.pending {
		if match(m) {
			e.pending = append(e.pending[:i], e.pending[i+1:]...)
			e.mu.Unlock()
			return m, nil
		}
	}
	e.mu.Unlock()
	deadline := time.After(d)
	for {
		select {
		case m, ok := <-e.msgs:
			if !ok {
				return nil, errors.New("the lobby closed the connection")
			}
			if match(m) {
				return m, nil
			}
			e.mu.Lock()
			e.pending = append(e.pending, m)
			e.mu.Unlock()
		case <-deadline:
			return nil, errors.New("no such lobby message in time")
		}
	}
}

// NextGame is the next target-game message with that command.
func (e *FakeEngine) NextGame(d time.Duration, command string) (map[string]any, error) {
	return e.Next(d, func(m map[string]any) bool { return m["target"] == "game" && m["command"] == command })
}

// Close ends both connections, as a game that quits.
func (e *FakeEngine) Close() {
	if e.ws != nil {
		_ = e.ws.Close()
	}
	if e.hand != nil {
		_ = e.hand.Close()
	}
}
