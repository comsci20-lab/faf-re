package main

import (
	"context"
	"encoding/json"
	"fmt"
	"io"
	"log"
	"net/http"
	"net/url"
	"strconv"
	"strings"
	"time"
)

// FAF has no public page per player and its API answers only a signed-in caller, so a player's FAF profile is read
// with their own access token when they use this service (authenticate), kept an hour, and shown to those who run
// lobbies (GET /api/v1/players/<uid>).

// Profile is what the service shows of a player's FAF account.
type Profile struct {
	UID     int             `json:"uid"`
	Login   string          `json:"login"`
	Since   string          `json:"since,omitempty"` // when the account was made
	Ratings []ProfileRating `json:"ratings"`
	Fetched string          `json:"fetched"`
}

// ProfileRating is one of the player's leaderboards: FAF's shown rating (mean - 3 deviations), games and wins.
type ProfileRating struct {
	Leaderboard string  `json:"leaderboard"` // technical name: global, ladder_1v1, tmm_2v2...
	Rating      float64 `json:"rating"`
	Games       int     `json:"games"`
	Won         int     `json:"won"`
}

type profileEntry struct {
	profile *Profile
	until   time.Time
}

const (
	profileKeep    = time.Hour
	profileRetry   = 10 * time.Minute // after a failed read
	defaultFafAPI  = "https://api.faforever.com"
	profileBodyMax = 1 << 20
)

// apiBase is FAF's API root from the configuration, or FAF's own.
func (c *Config) apiBase() string {
	if b := strings.TrimRight(strings.TrimSpace(c.FafAPI), "/"); b != "" {
		return b
	}
	return defaultFafAPI
}

// noteProfile reads the player's profile with their own token in the background when the kept one is older than an
// hour (or a failed read is older than ten minutes); the request that brought the token doesn't wait for it.
func (s *server) noteProfile(uid int, token string) {
	if uid <= 0 || token == "" {
		return
	}
	now := time.Now()
	s.profilesMu.Lock()
	if s.profiles == nil {
		s.profiles = map[int]profileEntry{}
	}
	e, ok := s.profiles[uid]
	if ok && now.Before(e.until) {
		s.profilesMu.Unlock()
		return
	}
	// Reserved for the read below, so concurrent requests start one read.
	s.profiles[uid] = profileEntry{profile: e.profile, until: now.Add(profileRetry)}
	s.profilesMu.Unlock()
	base := s.cfg.Load().apiBase()
	go func() {
		ctx, cancel := context.WithTimeout(s.ctx, 20*time.Second)
		defer cancel()
		p, err := s.readProfile(ctx, base, uid, token)
		if err != nil {
			log.Printf("profile of FAF %d: not read: %v", uid, err)
			return
		}
		s.profilesMu.Lock()
		s.profiles[uid] = profileEntry{profile: p, until: time.Now().Add(profileKeep)}
		s.profilesMu.Unlock()
		log.Printf("profile of FAF %d: %s, account since %s, %d leaderboards", uid, p.Login, p.Since, len(p.Ratings))
	}()
}

// profileOf is the kept profile of a FAF user, or nil.
func (s *server) profileOf(uid int) *Profile {
	s.profilesMu.Lock()
	defer s.profilesMu.Unlock()
	return s.profiles[uid].profile
}

// readProfile asks FAF's API (JSON:API) for the player and their leaderboard ratings with the player's own token.
func (s *server) readProfile(ctx context.Context, base string, uid int, token string) (*Profile, error) {
	var player struct {
		Data struct {
			ID         string `json:"id"`
			Attributes struct {
				Login      string `json:"login"`
				CreateTime string `json:"createTime"`
			} `json:"attributes"`
		} `json:"data"`
	}
	if err := s.apiGet(ctx, base+"/data/player/"+strconv.Itoa(uid)+"?fields%5Bplayer%5D=login,createTime", token, &player); err != nil {
		return nil, err
	}
	if player.Data.ID != strconv.Itoa(uid) || player.Data.Attributes.Login == "" {
		return nil, fmt.Errorf("the API's player record is for %q, not %d", player.Data.ID, uid)
	}
	p := &Profile{UID: uid, Login: player.Data.Attributes.Login, Since: player.Data.Attributes.CreateTime,
		Ratings: []ProfileRating{}, Fetched: time.Now().UTC().Format(time.RFC3339)}
	var ratings struct {
		Data []struct {
			Attributes struct {
				Rating     float64 `json:"rating"`
				TotalGames int     `json:"totalGames"`
				WonGames   int     `json:"wonGames"`
			} `json:"attributes"`
			Relationships struct {
				Leaderboard struct {
					Data struct {
						ID string `json:"id"`
					} `json:"data"`
				} `json:"leaderboard"`
			} `json:"relationships"`
		} `json:"data"`
		Included []struct {
			Type       string `json:"type"`
			ID         string `json:"id"`
			Attributes struct {
				TechnicalName string `json:"technicalName"`
			} `json:"attributes"`
		} `json:"included"`
	}
	q := url.Values{}
	q.Set("filter", "player.id=="+strconv.Itoa(uid))
	q.Set("include", "leaderboard")
	if err := s.apiGet(ctx, base+"/data/leaderboardRating?"+q.Encode(), token, &ratings); err != nil {
		// The player and account date stand without the ratings.
		log.Printf("profile of FAF %d: ratings not read: %v", uid, err)
		return p, nil
	}
	names := map[string]string{}
	for _, inc := range ratings.Included {
		if inc.Type == "leaderboard" {
			names[inc.ID] = inc.Attributes.TechnicalName
		}
	}
	for _, r := range ratings.Data {
		name := names[r.Relationships.Leaderboard.Data.ID]
		if name == "" {
			name = "leaderboard " + r.Relationships.Leaderboard.Data.ID
		}
		p.Ratings = append(p.Ratings, ProfileRating{Leaderboard: name, Rating: r.Attributes.Rating, Games: r.Attributes.TotalGames, Won: r.Attributes.WonGames})
	}
	return p, nil
}

func (s *server) apiGet(ctx context.Context, u, token string, out any) error {
	req, err := http.NewRequestWithContext(ctx, http.MethodGet, u, nil)
	if err != nil {
		return err
	}
	req.Header.Set("Authorization", "Bearer "+token)
	req.Header.Set("Accept", "application/vnd.api+json")
	resp, err := s.httpClient.Do(req)
	if err != nil {
		return err
	}
	defer resp.Body.Close()
	if resp.StatusCode != http.StatusOK {
		return fmt.Errorf("%s answered %d", strings.SplitN(u, "?", 2)[0], resp.StatusCode)
	}
	return json.NewDecoder(io.LimitReader(resp.Body, profileBodyMax)).Decode(out)
}

// GET /api/v1/players/<uid>: a player's FAF profile as read when they last used this service; for admins and
// organisers (those who run lobbies). 404 when the service holds none.
func (s *server) playerRoute(w http.ResponseWriter, cfg *Config, who Principal, rest string) {
	if !who.Admin && !cfg.canOrganiseAny(who) {
		fail(w, http.StatusForbidden, errForbidden)
		return
	}
	uid, err := strconv.Atoi(rest)
	if err != nil || uid <= 0 {
		fail(w, http.StatusBadRequest, fmt.Errorf("players/<FAF user id>, not %q", rest))
		return
	}
	p := s.profileOf(uid)
	if p == nil {
		fail(w, http.StatusNotFound, fmt.Errorf("no profile of FAF user %d: the service reads one when that player signs in to it", uid))
		return
	}
	writeJSON(w, http.StatusOK, map[string]any{"ok": true, "profile": p})
}
