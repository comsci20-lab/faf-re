package main

import (
	"net/http"
	"net/http/httptest"
	"strings"
	"sync/atomic"
	"testing"
	"time"

	"faf-main/tools/oidcmock"
)

// A player's FAF profile is read from FAF's API with their own token when they use the service, and shown to those who
// run lobbies; a player sees none, and a player the service hasn't met has none.
func TestProfiles(t *testing.T) {
	e := newEnv(t, nil, envOpts{store: testStore(t)})
	user := oidcmock.User{ID: uidPlayerA, Name: "PlayerA"}
	token := e.idp.AccessToken(user, []string{"openid", "public_profile", "lobby"}, time.Hour)
	var reads atomic.Int32
	api := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.Header.Get("Authorization") != "Bearer "+token {
			w.WriteHeader(http.StatusUnauthorized)
			return
		}
		w.Header().Set("Content-Type", "application/vnd.api+json")
		switch {
		case r.URL.Path == "/data/player/10":
			reads.Add(1)
			_, _ = w.Write([]byte(`{"data":{"type":"player","id":"10","attributes":{"login":"PlayerA","createTime":"2019-05-01T10:00:00Z"}}}`))
		case r.URL.Path == "/data/leaderboardRating" && r.URL.Query().Get("filter") == "player.id==10":
			_, _ = w.Write([]byte(`{"data":[{"type":"leaderboardRating","id":"7","attributes":{"rating":1523.4,"totalGames":412,"wonGames":230},` +
				`"relationships":{"leaderboard":{"data":{"type":"leaderboard","id":"1"}}}}],` +
				`"included":[{"type":"leaderboard","id":"1","attributes":{"technicalName":"global"}}]}`))
		default:
			w.WriteHeader(http.StatusNotFound)
		}
	}))
	defer api.Close()
	cfg := *e.s.cfg.Load()
	cfg.FafAPI = api.URL
	e.s.cfg.Store(&cfg)

	if code, out := e.do(nil, http.MethodGet, "/api/v1/me", nil, map[string]string{"Authorization": "Bearer " + token}); code != 200 {
		t.Fatalf("me: %d %v", code, out)
	}
	var profile map[string]any
	eventually(t, "profile read", func() bool {
		code, out := e.do(nil, http.MethodGet, "/api/v1/players/10", nil, e.adminHdr())
		if code != 200 {
			return false
		}
		profile = out["profile"].(map[string]any)
		return true
	})
	ratings := profile["ratings"].([]any)
	if profile["login"] != "PlayerA" || profile["since"] != "2019-05-01T10:00:00Z" || len(ratings) != 1 {
		t.Fatalf("profile: %v", profile)
	}
	if r := ratings[0].(map[string]any); r["leaderboard"] != "global" || r["rating"] != 1523.4 || r["games"] != float64(412) || r["won"] != float64(230) {
		t.Fatalf("rating: %v", r)
	}
	// Kept: the next request with the same token doesn't read it again.
	_, _ = e.do(nil, http.MethodGet, "/api/v1/me", nil, map[string]string{"Authorization": "Bearer " + token})
	time.Sleep(100 * time.Millisecond)
	if n := reads.Load(); n != 1 {
		t.Fatalf("read %d times", n)
	}
	// A player can't read profiles; nobody the service hasn't met has one.
	if code, _ := e.do(e.browser(uidPlayerA), http.MethodGet, "/api/v1/players/10", nil, nil); code != http.StatusForbidden {
		t.Fatalf("a player's read: %d", code)
	}
	if code, out := e.do(nil, http.MethodGet, "/api/v1/players/11", nil, e.adminHdr()); code != http.StatusNotFound ||
		!strings.Contains(out["error"].(string), "signs in") {
		t.Fatalf("unknown player: %d %v", code, out)
	}
	if code, _ := e.do(nil, http.MethodGet, "/api/v1/players/abc", nil, e.adminHdr()); code != http.StatusBadRequest {
		t.Fatalf("not an id: %d", code)
	}
}
