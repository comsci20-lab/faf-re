package main

// overview.go: GET /api/v1/overview, everything the master server holds now for its control panel: the hosts it
// follows (configured and self-registered) with their machines and running lobbies, the games players host on their
// own PCs, counts since the service started, and the last day of totals sampled every 30 s. It answers the admin role
// and the read-only monitor token (monitor_token_file), which opens this endpoint and nothing else.

import (
	"crypto/subtle"
	"encoding/json"
	"errors"
	"net/http"
	"sort"
	"strings"
	"sync"
	"time"
)

const (
	historyEvery  = 30 * time.Second
	historyPoints = 2880 // a day at historyEvery
)

// overviewStats is what happened since the service started, and the sampled totals.
type overviewStats struct {
	mu      sync.Mutex
	started time.Time
	counts  map[string]int
	peaks   map[string]int
	history []overviewPoint
}

// overviewPoint is one sample of the totals.
type overviewPoint struct {
	Time           string `json:"t"`
	Hosts          int    `json:"hosts"`
	HostsReachable int    `json:"hosts_reachable"`
	ServerLobbies  int    `json:"server_lobbies"`
	ServerPlayers  int    `json:"server_players"`
	Connected      int    `json:"server_connected"`
	PlayerGames    int    `json:"player_games"`
	PlayerPlayers  int    `json:"player_players"`
}

func newOverviewStats() *overviewStats {
	return &overviewStats{started: time.Now(), counts: map[string]int{}, peaks: map[string]int{}}
}

// count adds one to a counter: hosts_registered, hosts_left, hosts_expired, games_listed, games_ended, games_expired,
// seats_claimed, claims_refused.
func (o *overviewStats) count(name string) {
	o.mu.Lock()
	o.counts[name]++
	o.mu.Unlock()
}

// overviewHost is one host as the panel shows it.
type overviewHost struct {
	HostState
	Kind       string          `json:"kind"` // configured or registered
	URL        string          `json:"url"`
	SeenSecs   *float64        `json:"seen_seconds,omitempty"` // a registered host: since its last heartbeat
	Lobbies    []overviewLobby `json:"lobby_list"`
	Players    int             `json:"players"`   // human seats in its running lobbies
	Connected  int             `json:"connected"` // of those, in their lobby's server now
	AIs        int             `json:"ais"`
	LobbyCount map[string]int  `json:"lobby_states"` // running lobbies by state
	Stale      bool            `json:"stale"`        // its lobbies are what it said before it stopped answering
}

// overviewLobby is one of a host's lobbies, without join lines.
type overviewLobby struct {
	ID        string          `json:"id"`
	Name      string          `json:"name"`
	State     string          `json:"state"`
	Phase     string          `json:"phase"`
	Beat      int             `json:"beat"`
	Kind      string          `json:"kind"`
	Origin    string          `json:"origin"` // organised, hosted (a player's request) or host
	Map       json.RawMessage `json:"map"`
	Players   int             `json:"players"`
	AIs       int             `json:"ais"`
	Connected int             `json:"connected"` // players the lobby's server has in now
	Observers int             `json:"observers"`
	Created   string          `json:"created"`
	StartedAt string          `json:"started_at"`
	Stale     bool            `json:"stale"`
}

// overviewGame is a player-hosted game as the panel shows it.
type overviewGame struct {
	PlayerGame
	Claimed  int     `json:"claimed"`
	AgeSecs  float64 `json:"age_seconds"`
	SeenSecs float64 `json:"seen_seconds"`
}

type overviewTotals struct {
	Hosts              int `json:"hosts"`
	HostsReachable     int `json:"hosts_reachable"`
	HostsRegistered    int `json:"hosts_registered"`
	ServerLobbies      int `json:"server_lobbies"` // running lobbies on the hosts
	ServerGames        int `json:"server_games"`   // of those, in game
	ServerPlayers      int `json:"server_players"`
	ServerConnected    int `json:"server_connected"`
	PoolGames          int `json:"pool_games"`
	PoolQueued         int `json:"pool_queued"`
	CPUs               int `json:"cpus"`
	PlayerGames        int `json:"player_games"`
	PlayerGamesPlaying int `json:"player_games_playing"`
	PlayerPlayers      int `json:"player_players"`
	PlayerOpenSeats    int `json:"player_open_seats"`
}

// overviewRoute serves GET /api/v1/overview.
func (s *server) overviewRoute(w http.ResponseWriter, r *http.Request, cfg *Config) {
	if !s.monitorAllowed(r, cfg) {
		who, err := s.authenticate(r)
		if err != nil {
			fail(w, http.StatusUnauthorized, err)
			return
		}
		if !who.Admin {
			fail(w, http.StatusForbidden, errors.New("the overview is for admins and the monitor token"))
			return
		}
	}
	writeJSON(w, http.StatusOK, s.overview(cfg, time.Now()))
}

// monitorAllowed: the request carries the monitor token.
func (s *server) monitorAllowed(r *http.Request, cfg *Config) bool {
	bearer, ok := strings.CutPrefix(r.Header.Get("Authorization"), "Bearer ")
	return ok && cfg.monitorToken != "" &&
		subtle.ConstantTimeCompare([]byte(strings.TrimSpace(bearer)), []byte(cfg.monitorToken)) == 1
}

// overview is the panel's document at now.
func (s *server) overview(cfg *Config, now time.Time) map[string]any {
	hosts, games, totals := s.overviewParts(cfg, now)
	o := s.stats
	o.mu.Lock()
	counts := map[string]int{}
	for k, v := range o.counts {
		counts[k] = v
	}
	peaks := map[string]int{}
	for k, v := range o.peaks {
		peaks[k] = v
	}
	history := make([]overviewPoint, len(o.history)) // [] before the first sample, never null
	copy(history, o.history)
	started := o.started
	o.mu.Unlock()
	out := map[string]any{
		"ok": true, "now": now.UTC().Format(time.RFC3339), "started": started.UTC().Format(time.RFC3339),
		"uptime_seconds": now.Sub(started).Seconds(), "public_url": cfg.PublicURL,
		"heartbeat_seconds": cfg.Registration.HeartbeatSeconds, "player_games_on": cfg.Registration.PlayerGames,
		"history_every_seconds": historyEvery.Seconds(),
		"totals":                totals, "counts": counts, "peaks": peaks, "hosts": hosts, "player_games": games, "history": history,
		"provision": []map[string]any{},
	}
	if s.master != nil {
		out["master"] = s.master.state()
	}
	if s.prov != nil {
		out["provision"] = s.prov.view()
	}
	return out
}

func (s *server) overviewParts(cfg *Config, now time.Time) ([]overviewHost, []overviewGame, overviewTotals) {
	var t overviewTotals
	type regInfo struct {
		url  string
		seen time.Time
	}
	regd := map[string]regInfo{}
	s.regs.mu.Lock()
	for name, h := range s.regs.hosts {
		regd[name] = regInfo{url: h.cfg.URL, seen: h.seen}
	}
	games := make([]overviewGame, 0, len(s.regs.games))
	for _, g := range s.regs.games {
		og := overviewGame{PlayerGame: *g, Claimed: len(g.claims), SeenSecs: now.Sub(g.seen).Seconds()}
		if c, err := time.Parse(time.RFC3339, g.Created); err == nil {
			og.AgeSecs = now.Sub(c).Seconds()
		}
		games = append(games, og)
	}
	s.regs.mu.Unlock()
	sort.Slice(games, func(i, j int) bool {
		if games[i].Created != games[j].Created {
			return games[i].Created < games[j].Created
		}
		return games[i].ID < games[j].ID
	})
	for _, g := range games {
		t.PlayerGames++
		if g.State == "playing" {
			t.PlayerGamesPlaying++
		}
		t.PlayerPlayers += g.Players
		t.PlayerOpenSeats += g.OpenSeats
	}

	hosts := []overviewHost{}
	for _, p := range s.reg.all() {
		hs, lobbies := p.state()
		oh := overviewHost{HostState: hs, Kind: "configured", Lobbies: []overviewLobby{}, LobbyCount: map[string]int{}}
		if hc := cfg.host(hs.Name); hc != nil {
			oh.URL = hc.URL
		} else if ri, ok := regd[hs.Name]; ok {
			oh.Kind, oh.URL = "registered", ri.url
			secs := now.Sub(ri.seen).Seconds()
			oh.SeenSecs = &secs
			t.HostsRegistered++
		}
		for _, ls := range lobbies {
			l := ls.parsed()
			if !runningState(l.State) {
				continue
			}
			ol := overviewLobby{ID: l.ID, Name: l.Name, State: l.State, Phase: l.Phase, Beat: l.Beat, Kind: l.Kind,
				Origin: "host", Map: l.Map, Observers: len(l.Observers), Created: l.Created, StartedAt: l.StartedAt,
				Stale: ls.Stale}
			if ls.Meta != nil {
				ol.Origin = ls.Meta.Kind
			}
			for _, seat := range l.Seats {
				switch seat.Kind {
				case "ai":
					ol.AIs++
				case "human":
					ol.Players++
				}
			}
			ol.Connected = connectedSeats(ls.Status)
			oh.Players += ol.Players
			oh.Connected += ol.Connected
			oh.AIs += ol.AIs
			oh.LobbyCount[l.State]++
			oh.Stale = oh.Stale || ls.Stale
			oh.Lobbies = append(oh.Lobbies, ol)
			t.ServerLobbies++
			if l.State == "game" {
				t.ServerGames++
			}
		}
		sort.Slice(oh.Lobbies, func(i, j int) bool { return oh.Lobbies[i].Created < oh.Lobbies[j].Created })
		t.Hosts++
		if hs.Reachable {
			t.HostsReachable++
		}
		t.ServerPlayers += oh.Players
		t.ServerConnected += oh.Connected
		t.PoolGames += hs.PoolGames
		t.PoolQueued += hs.PoolQueued
		t.CPUs += hs.CPUs
		hosts = append(hosts, oh)
	}
	sort.Slice(hosts, func(i, j int) bool {
		if hosts[i].Kind != hosts[j].Kind {
			return hosts[i].Kind == "configured"
		}
		return hosts[i].Name < hosts[j].Name
	})
	return hosts, games, t
}

// connectedSeats is how many of a lobby server's seats are joined, not lost and not gone, from its status.
func connectedSeats(raw json.RawMessage) int {
	var st struct {
		Seats []struct {
			Joined bool `json:"joined"`
			Lost   bool `json:"lost"`
			Gone   bool `json:"gone"`
		} `json:"seats"`
	}
	if len(raw) == 0 || json.Unmarshal(raw, &st) != nil {
		return 0
	}
	n := 0
	for _, seat := range st.Seats {
		if seat.Joined && !seat.Lost && !seat.Gone {
			n++
		}
	}
	return n
}

// sampleOverview adds one point to the history and raises the peaks.
func (s *server) sampleOverview(now time.Time) {
	_, _, t := s.overviewParts(s.cfg.Load(), now)
	pt := overviewPoint{Time: now.UTC().Format(time.RFC3339), Hosts: t.Hosts, HostsReachable: t.HostsReachable,
		ServerLobbies: t.ServerLobbies, ServerPlayers: t.ServerPlayers, Connected: t.ServerConnected, PlayerGames: t.PlayerGames,
		PlayerPlayers: t.PlayerPlayers}
	o := s.stats
	o.mu.Lock()
	defer o.mu.Unlock()
	o.history = append(o.history, pt)
	if n := len(o.history) - historyPoints; n > 0 {
		o.history = append(o.history[:0], o.history[n:]...)
	}
	for k, v := range map[string]int{"hosts_reachable": t.HostsReachable, "server_lobbies": t.ServerLobbies,
		"server_players": t.ServerPlayers, "server_connected": t.ServerConnected, "player_games": t.PlayerGames, "player_players": t.PlayerPlayers} {
		if v > o.peaks[k] {
			o.peaks[k] = v
		}
	}
}

// sampleOverviews samples every historyEvery until the service stops.
func (s *server) sampleOverviews() {
	for {
		select {
		case <-s.ctx.Done():
			return
		case now := <-time.After(historyEvery):
			s.sampleOverview(now)
		}
	}
}
