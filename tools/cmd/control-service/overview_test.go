package main

import (
	"net/http"
	"os"
	"path/filepath"
	"testing"
	"time"
)

const monitorToken = "panel-monitor-token-0123456789"

// TestOverview: the panel's document holds the configured and the registered host with their lobbies and players,
// the players' own games, the counts since start and the sampled history; the monitor token reads it and nothing
// else, a player can't.
func TestOverview(t *testing.T) {
	cfgHost := newFakeHost(t, 10)
	cfgHost.addLobby(map[string]any{"id": "l1", "name": "cup final", "state": "game", "map": map[string]any{"id": "scmp_009"},
		"seats": []any{
			map[string]any{"seat": 1, "kind": "human", "uid": 10, "name": "P1"},
			map[string]any{"seat": 2, "kind": "human", "uid": 11, "name": "P2"},
			map[string]any{"seat": 3, "kind": "ai", "ai": "m28aicheat"},
		}, "observers": []any{}})
	cfgHost.setStatus("l1", map[string]any{"phase": "game", "seats": []any{
		map[string]any{"uid": 10, "joined": true}, map[string]any{"uid": 11, "joined": true, "lost": true}}})
	cfgHost.addLobby(map[string]any{"id": "l2", "name": "ended", "state": "ended", "seats": []any{}, "observers": []any{}})
	extHost := newFakeHost(t, 20)
	e := newEnv(t, map[string]*fakeHost{"ru-1": cfgHost}, envOpts{
		files: map[string]string{"alice.key": keyAlice, "monitor.token": monitorToken + "\n"},
		extraYAML: "monitor_token_file: monitor.token\nregistration:\n  heartbeat_seconds: 60\n  player_games: true\n" +
			"  operators:\n    - name: alice\n      key_file: alice.key\n",
	})
	reg := map[string]any{"name": "ext-1", "url": extHost.srv.URL, "token": extHost.token, "region": "eu"}
	if code, out := e.do(nil, http.MethodPost, "/api/v1/register/host", reg, operatorHdr(keyAlice)); code != 200 {
		t.Fatalf("register: %d %v", code, out)
	}
	a, b := e.browser(uidPlayerA), e.browser(uidPlayerB)
	game := map[string]any{"name": "A's game", "map": "scmp_009", "address": "203.0.113.7:27300", "players": 1,
		"max_players": 4, "state": "lobby", "seats": []string{"/connectserver 203.0.113.7:27300 /servertoken x /serveruid 1001"}}
	code, out := e.do(a, http.MethodPost, "/api/v1/games", game, nil)
	if code != 200 {
		t.Fatalf("list: %d %v", code, out)
	}
	id := out["game"].(map[string]any)["id"].(string)
	if code, out := e.do(b, http.MethodPost, "/api/v1/games/"+id+"/claim", nil, nil); code != 200 {
		t.Fatalf("claim: %d %v", code, out)
	}
	if code, _ := e.do(e.browser(uidOutsider), http.MethodPost, "/api/v1/games/"+id+"/claim", nil, nil); code != 409 {
		t.Fatalf("a claim with no seat left: %d, want 409", code)
	}

	monitor := map[string]string{"Authorization": "Bearer " + monitorToken}
	var doc map[string]any
	eventually(t, "both hosts polled", func() bool {
		_, doc = e.do(nil, http.MethodGet, "/api/v1/overview", nil, monitor)
		totals, _ := doc["totals"].(map[string]any)
		return totals != nil && totals["hosts_reachable"] == 2.0 && totals["server_lobbies"] == 1.0
	})
	if h, ok := doc["history"].([]any); !ok || len(h) != 0 {
		t.Errorf("history before the first sample: %#v, want []", doc["history"])
	}
	totals := doc["totals"].(map[string]any)
	for k, want := range map[string]float64{"hosts": 2, "hosts_registered": 1, "server_games": 1, "server_players": 2,
		"server_connected": 1, "player_games": 1, "player_players": 1, "player_open_seats": 0} {
		if totals[k] != want {
			t.Errorf("totals.%s = %v, want %v (%v)", k, totals[k], want, totals)
		}
	}
	hosts := doc["hosts"].([]any)
	first, second := hosts[0].(map[string]any), hosts[1].(map[string]any)
	if first["name"] != "ru-1" || first["kind"] != "configured" || second["name"] != "ext-1" ||
		second["kind"] != "registered" || second["operator"] != "alice" || second["seen_seconds"] == nil {
		t.Errorf("hosts: %v", hosts)
	}
	lobbies := first["lobby_list"].([]any)
	if len(lobbies) != 1 {
		t.Fatalf("ru-1's running lobbies: %v", lobbies)
	}
	l := lobbies[0].(map[string]any)
	if l["id"] != "l1" || l["players"] != 2.0 || l["ais"] != 1.0 || l["connected"] != 1.0 || l["join"] != nil {
		t.Errorf("lobby: %v", l)
	}
	games := doc["player_games"].([]any)
	g := games[0].(map[string]any)
	if len(games) != 1 || g["claimed"] != 1.0 || g["host_name"] != "PlayerA" || g["seats"] != nil {
		t.Errorf("player games: %v", games)
	}
	counts := doc["counts"].(map[string]any)
	for k, want := range map[string]float64{"hosts_registered": 1, "games_listed": 1, "seats_claimed": 1, "claims_refused": 1} {
		if counts[k] != want {
			t.Errorf("counts.%s = %v, want %v (%v)", k, counts[k], want, counts)
		}
	}

	// A sample goes into the history and the peaks; the history keeps a day.
	e.s.sampleOverview(time.Now())
	_, doc = e.do(nil, http.MethodGet, "/api/v1/overview", nil, monitor)
	history := doc["history"].([]any)
	if len(history) != 1 || history[0].(map[string]any)["server_players"] != 2.0 ||
		doc["peaks"].(map[string]any)["player_games"] != 1.0 {
		t.Errorf("history %v, peaks %v", history, doc["peaks"])
	}
	for i := 0; i < historyPoints+5; i++ {
		e.s.sampleOverview(time.Now())
	}
	e.s.stats.mu.Lock()
	kept := len(e.s.stats.history)
	e.s.stats.mu.Unlock()
	if kept != historyPoints {
		t.Errorf("history kept %d points, want %d", kept, historyPoints)
	}

	// Who may read it: the admin yes; a player, nobody, or the monitor token anywhere else, no.
	if code, _ := e.do(nil, http.MethodGet, "/api/v1/overview", nil, e.adminHdr()); code != 200 {
		t.Errorf("admin: %d", code)
	}
	if code, _ := e.do(a, http.MethodGet, "/api/v1/overview", nil, nil); code != 403 {
		t.Errorf("player: %d, want 403", code)
	}
	if code, _ := e.do(nil, http.MethodGet, "/api/v1/overview", nil, nil); code != 401 {
		t.Errorf("nobody: %d, want 401", code)
	}
	if code, _ := e.do(nil, http.MethodGet, "/api/v1/hosts", nil, monitor); code != 401 {
		t.Errorf("the monitor token on /api/v1/hosts: %d, want 401", code)
	}

	// Expiry counts.
	e.s.expireOnce(time.Now().Add(time.Hour))
	_, doc = e.do(nil, http.MethodGet, "/api/v1/overview", nil, monitor)
	counts = doc["counts"].(map[string]any)
	if counts["hosts_expired"] != 1.0 || counts["games_expired"] != 1.0 {
		t.Errorf("expiry counts: %v", counts)
	}
}

// TestMonitorTokenMustBeItsOwn: the monitor token can't be the admin token or an operator key.
func TestMonitorTokenMustBeItsOwn(t *testing.T) {
	for _, tc := range []struct{ name, yaml string }{
		{"admin", "monitor_token_file: admin.token\n"},
		{"operator", "monitor_token_file: alice.key\nregistration:\n  operators:\n    - name: alice\n      key_file: alice.key\n"},
	} {
		dir := t.TempDir()
		writeFile(t, dir, "admin.token", "control-admin-token-0123456789")
		writeFile(t, dir, "alice.key", keyAlice)
		writeFile(t, dir, "control.yaml", "listen: 127.0.0.1:0\nadmin_token_file: admin.token\n"+
			"oidc:\n  issuer: http://127.0.0.1:1\n  client_id: x\n"+tc.yaml)
		if _, err := loadConfig(filepath.Join(dir, "control.yaml")); err == nil {
			t.Errorf("%s: loaded", tc.name)
		}
	}
}

func writeFile(t *testing.T, dir, name, text string) {
	t.Helper()
	if err := os.WriteFile(filepath.Join(dir, name), []byte(text), 0o600); err != nil {
		t.Fatal(err)
	}
}
