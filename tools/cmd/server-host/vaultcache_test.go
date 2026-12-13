package main

import (
	"archive/zip"
	"bytes"
	"encoding/json"
	"errors"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"strconv"
	"strings"
	"sync"
	"testing"
	"time"
)

// mapZip is a map archive: files by their path in the archive.
func mapZip(t *testing.T, files map[string]string) []byte {
	t.Helper()
	var buf bytes.Buffer
	zw := zip.NewWriter(&buf)
	for name, text := range files {
		w, err := zw.Create(name)
		if err != nil {
			t.Fatal(err)
		}
		_, _ = w.Write([]byte(text))
	}
	if err := zw.Close(); err != nil {
		t.Fatal(err)
	}
	return buf.Bytes()
}

// fakeVault is FAF's content server: <folder>.zip from archives, 404 for the rest; gate (when set) holds each answer
// until it closes.
type fakeVault struct {
	mu       sync.Mutex
	archives map[string][]byte
	gate     chan struct{}
	asked    map[string]int
}

func (v *fakeVault) ServeHTTP(w http.ResponseWriter, r *http.Request) {
	name := strings.TrimSuffix(strings.TrimPrefix(r.URL.Path, "/maps/"), ".zip")
	v.mu.Lock()
	body, ok := v.archives[name]
	gate := v.gate
	v.asked[name]++
	v.mu.Unlock()
	if !ok {
		http.NotFound(w, r)
		return
	}
	w.Header().Set("Content-Length", strconv.Itoa(len(body)))
	w.WriteHeader(http.StatusOK)
	half := len(body) / 2
	_, _ = w.Write(body[:half])
	if f, ok := w.(http.Flusher); ok {
		f.Flush()
	}
	if gate != nil {
		<-gate
	}
	_, _ = w.Write(body[half:])
}

const testVaultMap = "test_map.v0001"

func goodArchive(t *testing.T) []byte {
	return mapZip(t, map[string]string{
		testVaultMap + "/Test_Map_scenario.lua": setonsScenario,
		testVaultMap + "/Test_Map.scmap":        strings.Repeat("x", 4096),
		testVaultMap + "/Test_Map_save.lua":     "Scenario = {}",
	})
}

func newFakeVault(t *testing.T) (*fakeVault, string) {
	v := &fakeVault{archives: map[string][]byte{}, asked: map[string]int{}}
	srv := httptest.NewServer(v)
	t.Cleanup(srv.Close)
	return v, srv.URL + "/maps/"
}

func waitDownload(t *testing.T, d *MapDownload) error {
	t.Helper()
	select {
	case <-d.finished:
		return d.err
	case <-time.After(10 * time.Second):
		t.Fatal("the download didn't end")
		return nil
	}
}

func TestVaultCacheDownloadsAndChecks(t *testing.T) {
	v, base := newFakeVault(t)
	v.archives[testVaultMap] = goodArchive(t)
	v.archives["two_folders.v0001"] = mapZip(t, map[string]string{"two_folders.v0001/a_scenario.lua": setonsScenario, "other/b.lua": "x"})
	v.archives["escape.v0001"] = mapZip(t, map[string]string{"escape.v0001/a_scenario.lua": setonsScenario, "escape.v0001/../../evil.lua": "x"})
	v.archives["coop_map.v0001"] = mapZip(t, map[string]string{"coop_map.v0001/c_scenario.lua": strings.Replace(setonsScenario, "type = 'skirmish'", "type = 'campaign_coop'", 1)})
	v.archives["wrong_name.v0001"] = mapZip(t, map[string]string{"another.v0001/a_scenario.lua": setonsScenario})
	if !strings.Contains(setonsScenario, "type = 'skirmish'") {
		t.Fatal("the test scenario names no skirmish type; the coop case tests nothing")
	}
	dir := t.TempDir()
	c, err := newVaultCache(dir, base)
	if err != nil {
		t.Fatal(err)
	}
	changed := 0
	c.changed = func() { changed++ }

	if _, err := c.fetch("SCMP_009"); err == nil {
		t.Fatal("a retail map's name was fetched from the vault")
	}
	d, err := c.fetch(strings.ToUpper(testVaultMap))
	if err != nil {
		t.Fatal(err)
	}
	if err := waitDownload(t, d); err != nil {
		t.Fatal(err)
	}
	if st, err := os.Stat(filepath.Join(dir, testVaultMap, "Test_Map_scenario.lua")); err != nil || st.Size() == 0 {
		t.Fatalf("the map isn't unpacked: %v", err)
	}
	if view := d.view(); view.Done != view.Total || view.Total == 0 {
		t.Fatalf("progress at the end %+v", view)
	}
	cv := c.view()
	if len(cv.Maps) != 1 || cv.Maps[0].Folder != testVaultMap || cv.UsedBytes < 4096 || changed == 0 {
		t.Fatalf("cache after the download %+v (changed %d)", cv, changed)
	}
	if got := scanMaps([]mapDir{{"downloaded", dir}}); len(got) != 1 || got[0].ID != testVaultMap || got[0].Source != "downloaded" {
		t.Fatalf("the host's map list %+v", got)
	}
	idx, _ := os.ReadFile(filepath.Join(dir, cacheIndexName))
	if !strings.Contains(string(idx), testVaultMap) {
		t.Fatalf("index %s", idx)
	}

	for name, want := range map[string]string{
		"two_folders.v0001": "more than one folder",
		"escape.v0001":      "leave its folder",
		"coop_map.v0001":    "campaign coop map",
		"wrong_name.v0001":  "not \"wrong_name.v0001\"",
		"missing.v0001":     "not in FAF's map vault",
	} {
		d, err := c.fetch(name)
		if err != nil {
			t.Fatalf("%s: %v", name, err)
		}
		err = waitDownload(t, d)
		if err == nil || !strings.Contains(err.Error(), want) {
			t.Fatalf("%s: %v, want %q", name, err, want)
		}
		if _, err := os.Stat(filepath.Join(dir, name)); !errors.Is(err, os.ErrNotExist) {
			t.Fatalf("%s left a folder", name)
		}
		// A failed map isn't asked from the vault again for a while.
		if _, err := c.fetch(name); err == nil {
			t.Fatalf("%s fetched again at once", name)
		}
	}
	if _, err := os.Stat(filepath.Join(dir, "..", "evil.lua")); err == nil {
		t.Fatal("an archive wrote outside the cache")
	}
	if c.downloading("missing.v0001") != nil {
		t.Fatal("a failed download is still listed")
	}
	entries, _ := os.ReadDir(dir)
	for _, e := range entries {
		if strings.HasPrefix(e.Name(), ".") && e.Name() != "."+cacheIndexName {
			t.Fatalf("left over: %s", e.Name())
		}
	}
}

func TestVaultCacheEvictsLeastRecentlyUsed(t *testing.T) {
	dir := t.TempDir()
	mk := func(name string, size int) {
		if err := os.MkdirAll(filepath.Join(dir, name), 0o755); err != nil {
			t.Fatal(err)
		}
		_ = os.WriteFile(filepath.Join(dir, name, "x.scmap"), bytes.Repeat([]byte{1}, size), 0o644)
	}
	mk("old.v0001", 40<<20)
	mk("mid.v0001", 40<<20)
	mk("new.v0001", 40<<20)
	_ = os.MkdirAll(filepath.Join(dir, ".broken.v0001.part"), 0o755)
	c, err := newVaultCache(dir, "http://127.0.0.1:1/")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := os.Stat(filepath.Join(dir, ".broken.v0001.part")); err == nil {
		t.Fatal("an unfinished download was kept")
	}
	now := time.Now()
	c.mu.Lock()
	if len(c.index.Maps) != 3 {
		t.Fatalf("taken in: %d", len(c.index.Maps))
	}
	c.index.Maps["old.v0001"].LastUsed = now.Add(-72 * time.Hour)
	c.index.Maps["mid.v0001"].LastUsed = now.Add(-48 * time.Hour)
	c.index.Maps["new.v0001"].LastUsed = now.Add(-1 * time.Hour)
	c.mu.Unlock()
	busy := map[string]bool{"old.v0001": true}
	c.inUse = func() map[string]bool { return busy }

	// 120 MB cached, cap 100 MB: the least recently used map nobody uses goes (mid), the one in use (old) stays.
	if err := c.setSettings(CacheSettings{MaxBytes: 100 << 20, MaxDays: 0}); err != nil {
		t.Fatal(err)
	}
	if _, err := os.Stat(filepath.Join(dir, "mid.v0001")); err == nil {
		t.Fatal("mid.v0001 wasn't removed for room")
	}
	for _, kept := range []string{"old.v0001", "new.v0001"} {
		if _, err := os.Stat(filepath.Join(dir, kept)); err != nil {
			t.Fatalf("%s removed", kept)
		}
	}
	// A map the cap can't hold beside the ones in use is refused, not squeezed in.
	busy = map[string]bool{"old.v0001": true, "new.v0001": true}
	if err := c.makeRoom(30<<20, ""); err == nil || !strings.Contains(err.Error(), "full of maps in use") {
		t.Fatalf("room beside maps in use: %v", err)
	}
	if err := c.makeRoom(200<<20, ""); err == nil {
		t.Fatal("a map larger than the cache was given room")
	}
	if err := c.remove("old.v0001"); err == nil {
		t.Fatal("the operator removed a map in use")
	}
	// The age limit: in use counts as used now; new.v0001 unused for 3 days goes with a 2-day limit.
	busy = map[string]bool{"old.v0001": true}
	c.mu.Lock()
	c.index.Maps["new.v0001"].LastUsed = now.Add(-72 * time.Hour)
	c.mu.Unlock()
	if err := c.setSettings(CacheSettings{MaxBytes: 1 << 30, MaxDays: 2}); err != nil {
		t.Fatal(err)
	}
	if _, err := os.Stat(filepath.Join(dir, "new.v0001")); err == nil {
		t.Fatal("a map unused past the age limit was kept")
	}
	cv := c.view()
	if len(cv.Maps) != 1 || cv.Maps[0].Folder != "old.v0001" || !cv.Maps[0].InUse || now.Sub(cv.Maps[0].LastUsed) > time.Minute {
		t.Fatalf("after the sweep %+v", cv.Maps)
	}
	busy = map[string]bool{}
	if err := c.remove("old.v0001"); err != nil {
		t.Fatal(err)
	}
	// The index outlives the host; a folder removed by hand leaves it on the next start.
	mk("hand.v0001", 1<<20)
	c2, err := newVaultCache(dir, "")
	if err != nil {
		t.Fatal(err)
	}
	if v := c2.view(); len(v.Maps) != 1 || v.Maps[0].Folder != "hand.v0001" || v.Settings.MaxDays != 2 {
		t.Fatalf("reopened %+v", v)
	}
	if err := c2.setSettings(CacheSettings{MaxBytes: 1 << 20}); err == nil {
		t.Fatal("a cap under 64 MB was taken")
	}
}

// A player asks for a vault map the host lacks: the request downloads it, shows its progress, then waits in the queue
// like any other; a map the vault lacks ends the request refused; a cancel while downloading ends it.
func TestRequestDownloadsAMissingMap(t *testing.T) {
	v, base := newFakeVault(t)
	v.archives[testVaultMap] = goodArchive(t)
	v.archives["slow.v0001"] = mapZip(t, map[string]string{"slow.v0001/s_scenario.lua": setonsScenario})
	gate := make(chan struct{})
	v.gate = gate

	m := testManager(t)
	m.cfg.maxLobbies = 0 // nothing starts: a placed request waits in the queue
	cacheDir := t.TempDir()
	c, err := newVaultCache(cacheDir, base)
	if err != nil {
		t.Fatal(err)
	}
	fixed := m.maps()
	m.maps = func() []Map {
		return append(append([]Map(nil), fixed...), scanMaps([]mapDir{{"downloaded", cacheDir}})...)
	}
	m.vault = c
	c.inUse = m.mapsInUse
	if _, err := m.updatePool(PoolUpdate{Enabled: boolp(true), CPUs: &[]int{1}, MaxGames: intp(2), Cores: intp(1), MaxQueue: intp(4)}); err != nil {
		t.Fatal(err)
	}

	if _, status, err := m.submitRequest(RequestBody{Player: "Ann", Map: "scmp_999"}, "198.51.100.1"); err == nil || status != http.StatusBadRequest {
		t.Fatalf("a retail name the host lacks: %d %v", status, err)
	}
	a, status, err := m.submitRequest(RequestBody{Player: "Ann", Map: testVaultMap}, "198.51.100.1")
	if err != nil || status != http.StatusOK || a.State != "downloading" || a.Download == nil || a.Download.Folder != testVaultMap {
		t.Fatalf("request for a vault map: %d %v %+v", status, err, a)
	}
	if busy := m.mapsInUse(); !busy[testVaultMap] {
		t.Fatalf("a downloading map isn't in use: %v", busy)
	}
	// Half the archive is sent; the view shows it.
	deadline := time.Now().Add(5 * time.Second)
	for {
		got, err := m.getRequest(a.ID, a.Key)
		if err != nil {
			t.Fatal(err)
		}
		if got.Download != nil && got.Download.Done > 0 && got.Download.Total > got.Download.Done {
			break
		}
		if time.Now().After(deadline) {
			t.Fatalf("no progress shown: %+v", got.Download)
		}
		time.Sleep(10 * time.Millisecond)
	}
	b, _, err := m.submitRequest(RequestBody{Player: "Bo", Map: "slow.v0001"}, "198.51.100.2")
	if err != nil || b.State != "downloading" {
		t.Fatalf("second request %v %+v", err, b)
	}
	if v, _, err := m.cancelRequest(b.ID, b.Key); err != nil || v.State != "cancelled" {
		t.Fatalf("cancel while downloading: %v %+v", err, v)
	}
	close(gate)
	waitState := func(id, key, want string) *RequestView {
		t.Helper()
		deadline := time.Now().Add(10 * time.Second)
		for {
			got, err := m.getRequest(id, key)
			if err != nil {
				t.Fatal(err)
			}
			if got.State == want {
				return got
			}
			if time.Now().After(deadline) {
				t.Fatalf("request %s: %s, want %s (%v)", id, got.State, want, got.Reason)
			}
			time.Sleep(10 * time.Millisecond)
		}
	}
	got := waitState(a.ID, a.Key, "queued")
	if got.Download != nil || got.Position == nil || *got.Position != 1 {
		t.Fatalf("after the download %+v", got)
	}
	if q := m.listQueue(); len(q) != 1 || q[0].Map.ID != testVaultMap {
		t.Fatalf("queue %+v", q)
	}
	if bv := waitState(b.ID, b.Key, "cancelled"); bv.Lobby != nil {
		t.Fatalf("the cancelled request %+v", bv)
	}
	// The cancelled request's map still came into the cache, for the next game.
	deadline = time.Now().Add(10 * time.Second)
	for c.downloading("slow.v0001") != nil && time.Now().Before(deadline) {
		time.Sleep(10 * time.Millisecond)
	}
	if _, err := os.Stat(filepath.Join(cacheDir, "slow.v0001")); err != nil {
		t.Fatal("the cancelled request's map wasn't kept")
	}
	if q := m.listQueue(); len(q) != 1 {
		t.Fatalf("the cancelled request was queued: %+v", q)
	}

	r, _, err := m.submitRequest(RequestBody{Player: "Cy", Map: "nowhere.v0003"}, "198.51.100.3")
	if err != nil || r.State != "downloading" {
		t.Fatalf("request for a map the vault lacks: %v %+v", err, r)
	}
	refused := waitState(r.ID, r.Key, "refused")
	if refused.Reason == nil || !strings.Contains(*refused.Reason, "not in FAF's map vault") {
		t.Fatalf("reason %v", refused.Reason)
	}
	// Asked again soon after: refused at once, without asking the vault again.
	if _, status, err := m.submitRequest(RequestBody{Player: "Cy", Map: "nowhere.v0003"}, "198.51.100.3"); err == nil || status != http.StatusBadRequest {
		t.Fatalf("second ask for a missing map: %d %v", status, err)
	}
	v.mu.Lock()
	asked := v.asked["nowhere.v0003"]
	v.mu.Unlock()
	if asked != 1 {
		t.Fatalf("the vault was asked %d times", asked)
	}
}

func TestMapCacheAPI(t *testing.T) {
	v, base := newFakeVault(t)
	v.archives[testVaultMap] = goodArchive(t)
	m := testManager(t)
	c, err := newVaultCache(t.TempDir(), base)
	if err != nil {
		t.Fatal(err)
	}
	m.vault = c
	a := &api{token: "0123456789abcdef0123", m: m, maps: m.maps}
	call := func(method, path, body string) (int, map[string]any) {
		req := httptest.NewRequest(method, path, strings.NewReader(body))
		req.Header.Set("Authorization", "Bearer 0123456789abcdef0123")
		w := httptest.NewRecorder()
		a.ServeHTTP(w, req)
		var doc map[string]any
		_ = json.Unmarshal(w.Body.Bytes(), &doc)
		return w.Code, doc
	}
	if code, _ := call(http.MethodPost, "/api/v1/maps/cache/scmp_009", ""); code != http.StatusConflict {
		t.Fatalf("preload of a map the host has: %d", code)
	}
	if code, doc := call(http.MethodPost, "/api/v1/maps/cache/"+testVaultMap, ""); code != http.StatusOK {
		t.Fatalf("preload: %d %v", code, doc)
	}
	deadline := time.Now().Add(10 * time.Second)
	for c.downloading(testVaultMap) != nil && time.Now().Before(deadline) {
		time.Sleep(10 * time.Millisecond)
	}
	code, doc := call(http.MethodGet, "/api/v1/maps/cache", "")
	cache, _ := doc["cache"].(map[string]any)
	if maps, _ := cache["maps"].([]any); code != http.StatusOK || len(maps) != 1 {
		t.Fatalf("list: %d %v", code, doc)
	}
	if code, _ := call(http.MethodPut, "/api/v1/maps/cache", `{"max_bytes": 1073741824, "max_days": 7}`); code != http.StatusOK {
		t.Fatalf("limits: %d", code)
	}
	if code, _ := call(http.MethodPut, "/api/v1/maps/cache", `{"max_bytes": 1}`); code != http.StatusBadRequest {
		t.Fatalf("a tiny cap: %d", code)
	}
	if code, _ := call(http.MethodDelete, "/api/v1/maps/cache/"+testVaultMap, ""); code != http.StatusOK {
		t.Fatalf("remove: %d", code)
	}
	if code, _ := call(http.MethodDelete, "/api/v1/maps/cache/"+testVaultMap, ""); code != http.StatusConflict {
		t.Fatalf("remove twice: %d", code)
	}
	req := httptest.NewRequest(http.MethodGet, "/api/v1/maps/cache", nil)
	w := httptest.NewRecorder()
	a.ServeHTTP(w, req)
	if w.Code != http.StatusUnauthorized {
		t.Fatalf("without the token: %d", w.Code)
	}
}
