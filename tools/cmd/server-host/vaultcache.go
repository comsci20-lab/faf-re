package main

import (
	"archive/zip"
	"context"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"log"
	"net/http"
	"net/url"
	"os"
	"path/filepath"
	"regexp"
	"sort"
	"strings"
	"sync"
	"sync/atomic"
	"time"
)

// The map cache (docs/servers/CONTROL_SERVICE.md "Maps from FAF's vault"): a player may ask for a map this host doesn't have.
// When its name is a vault map's folder (<name>.v<NNNN>), the host downloads it from FAF's content server into the
// cache folder, which the game server mounts like the vault's maps folder, and keeps it for the next game. The cache
// keeps under its size cap and forgets maps no game used for its age limit: the least recently used go first, never
// one that a lobby or a queued request uses. Maps in the other folders are never touched.

// reVaultFolder is a vault map's folder name: its lower-case name and version, as FAF's content server names the
// archive (<folder>.zip). Retail maps (SCMP_009) are never downloaded.
var reVaultFolder = regexp.MustCompile(`^[a-z0-9_][a-z0-9_ .()'+-]{0,95}\.v[0-9]{4}$`)

const (
	defaultVaultURL      = "https://content.faforever.com/maps/"
	defaultCacheMaxBytes = 20 << 30 // 20 GiB
	defaultCacheMaxDays  = 30
	maxMapArchive        = 1 << 30 // an archive larger than this isn't a map
	maxMapUnpacked       = 3 << 30 // nor one that unpacks into more
	maxMapEntries        = 4096
	cacheIndexName       = "cache.json"
	failedRetry          = 10 * time.Minute // a map that failed isn't asked from the vault again before this
	downloadTimeout      = 15 * time.Minute
)

// CacheEntry is one downloaded map as the cache keeps it.
type CacheEntry struct {
	Folder     string    `json:"folder"`
	Bytes      int64     `json:"bytes"`
	Downloaded time.Time `json:"downloaded"`
	LastUsed   time.Time `json:"last_used"`
}

// CacheSettings are the operator's limits; kept in the cache's index.
type CacheSettings struct {
	MaxBytes int64 `json:"max_bytes"`
	MaxDays  int   `json:"max_days"` // 0: maps stay until the size cap needs their room
}

type cacheIndex struct {
	Settings CacheSettings          `json:"settings"`
	Maps     map[string]*CacheEntry `json:"maps"` // by lower-case folder
}

// MapDownload is a download in progress (or just finished).
type MapDownload struct {
	folder   string
	done     atomic.Int64
	total    atomic.Int64 // 0 while unknown
	finished chan struct{}
	err      error // set before finished closes
}

// DownloadView is a download as the API shows it.
type DownloadView struct {
	Folder string `json:"folder"`
	Done   int64  `json:"done"`
	Total  int64  `json:"total"` // 0 while unknown
}

func (d *MapDownload) view() DownloadView {
	return DownloadView{Folder: d.folder, Done: d.done.Load(), Total: d.total.Load()}
}

type vaultCache struct {
	dir     string
	baseURL string
	client  *http.Client
	// inUse is every map id a lobby, a queued game or a waiting request names now; nil means none.
	inUse func() map[string]bool
	// changed runs after the cache's folder changes, so the host's map list is read again.
	changed func()

	mu      sync.Mutex
	index   cacheIndex
	running map[string]*MapDownload
	failed  map[string]failedFetch
}

type failedFetch struct {
	at  time.Time
	err error
}

// CacheView is GET /api/v1/maps/cache.
type CacheView struct {
	Dir       string           `json:"dir"`
	Settings  CacheSettings    `json:"settings"`
	UsedBytes int64            `json:"used_bytes"`
	Maps      []CacheEntryView `json:"maps"`
	Downloads []DownloadView   `json:"downloads"`
}

// CacheEntryView is one cached map with whether something uses it now.
type CacheEntryView struct {
	CacheEntry
	InUse bool `json:"in_use"`
}

// newVaultCache opens (or makes) the cache folder: its index is read, folders it doesn't list are taken in, entries
// whose folder is gone are dropped, and unfinished downloads are cleared away.
func newVaultCache(dir, baseURL string) (*vaultCache, error) {
	if err := os.MkdirAll(dir, 0o755); err != nil {
		return nil, err
	}
	if baseURL == "" {
		baseURL = defaultVaultURL
	}
	c := &vaultCache{dir: dir, baseURL: strings.TrimRight(baseURL, "/") + "/", client: &http.Client{Timeout: downloadTimeout},
		running: map[string]*MapDownload{}, failed: map[string]failedFetch{}}
	c.index = cacheIndex{Settings: CacheSettings{MaxBytes: defaultCacheMaxBytes, MaxDays: defaultCacheMaxDays}, Maps: map[string]*CacheEntry{}}
	if b, err := os.ReadFile(filepath.Join(dir, cacheIndexName)); err == nil {
		var idx cacheIndex
		if err := json.Unmarshal(b, &idx); err != nil {
			log.Printf("map cache: %s unreadable (%v): starting a new index", cacheIndexName, err)
		} else {
			if idx.Settings.MaxBytes > 0 {
				c.index.Settings = idx.Settings
			}
			for k, e := range idx.Maps {
				if e != nil {
					c.index.Maps[k] = e
				}
			}
		}
	}
	entries, err := os.ReadDir(dir)
	if err != nil {
		return nil, err
	}
	present := map[string]string{}
	for _, e := range entries {
		name := e.Name()
		if strings.HasPrefix(name, ".") { // an unfinished download (.<folder>.part, .<folder>.zip)
			_ = os.RemoveAll(filepath.Join(dir, name))
			continue
		}
		if !e.IsDir() {
			continue
		}
		present[strings.ToLower(name)] = name
	}
	for k := range c.index.Maps {
		if _, ok := present[k]; !ok {
			delete(c.index.Maps, k)
		}
	}
	for k, name := range present {
		if _, ok := c.index.Maps[k]; ok {
			continue
		}
		at := time.Now()
		if st, err := os.Stat(filepath.Join(dir, name)); err == nil {
			at = st.ModTime()
		}
		c.index.Maps[k] = &CacheEntry{Folder: name, Bytes: dirBytes(filepath.Join(dir, name)), Downloaded: at, LastUsed: at}
	}
	c.mu.Lock()
	err = c.saveLocked()
	c.mu.Unlock()
	return c, err
}

func dirBytes(dir string) int64 {
	var n int64
	_ = filepath.WalkDir(dir, func(_ string, d os.DirEntry, err error) error {
		if err == nil && !d.IsDir() {
			if info, err := d.Info(); err == nil {
				n += info.Size()
			}
		}
		return nil
	})
	return n
}

// saveLocked writes the index (through a temporary file, so a crash never leaves half of one); the caller holds mu.
func (c *vaultCache) saveLocked() error {
	b, err := json.MarshalIndent(c.index, "", "  ")
	if err != nil {
		return err
	}
	tmp := filepath.Join(c.dir, "."+cacheIndexName)
	if err := os.WriteFile(tmp, b, 0o644); err != nil {
		return err
	}
	return os.Rename(tmp, filepath.Join(c.dir, cacheIndexName))
}

func (c *vaultCache) usedLocked() int64 {
	var n int64
	for _, e := range c.index.Maps {
		n += e.Bytes
	}
	return n
}

func (c *vaultCache) inUseNow() map[string]bool {
	if c.inUse == nil {
		return map[string]bool{}
	}
	if m := c.inUse(); m != nil {
		return m
	}
	return map[string]bool{}
}

// fetchable says whether a missing map may come from the vault: its name is a vault folder's and it didn't fail lately.
func (c *vaultCache) fetchable(id string) error {
	id = strings.ToLower(strings.TrimSpace(id))
	if !reVaultFolder.MatchString(id) {
		return fmt.Errorf("%q isn't a map from FAF's vault (<name>.v<NNNN>)", id)
	}
	c.mu.Lock()
	defer c.mu.Unlock()
	if f, ok := c.failed[id]; ok && time.Since(f.at) < failedRetry {
		return f.err
	}
	return nil
}

// fetch starts the map's download, or joins the one already running; the download ends when finished closes.
func (c *vaultCache) fetch(id string) (*MapDownload, error) {
	if err := c.fetchable(id); err != nil {
		return nil, err
	}
	id = strings.ToLower(strings.TrimSpace(id))
	c.mu.Lock()
	defer c.mu.Unlock()
	if d, ok := c.running[id]; ok {
		return d, nil
	}
	d := &MapDownload{folder: id, finished: make(chan struct{})}
	c.running[id] = d
	go func() {
		err := c.download(d)
		c.mu.Lock()
		delete(c.running, id)
		if err != nil {
			c.failed[id] = failedFetch{time.Now(), err}
		} else {
			delete(c.failed, id)
		}
		c.mu.Unlock()
		d.err = err
		close(d.finished)
		if err != nil {
			log.Printf("map cache: %s: %v", id, err)
		}
	}()
	return d, nil
}

// running download of id, nil when none.
func (c *vaultCache) downloading(id string) *MapDownload {
	c.mu.Lock()
	defer c.mu.Unlock()
	return c.running[strings.ToLower(id)]
}

var errNotInVault = errors.New("not in FAF's map vault")

// download fetches the archive, checks and unpacks it, makes room and takes the map in.
func (c *vaultCache) download(d *MapDownload) error {
	start := time.Now()
	ctx, cancel := context.WithTimeout(context.Background(), downloadTimeout)
	defer cancel()
	req, err := http.NewRequestWithContext(ctx, http.MethodGet, c.baseURL+url.PathEscape(d.folder)+".zip", nil)
	if err != nil {
		return err
	}
	req.Header.Set("User-Agent", "scfa-server-host")
	resp, err := c.client.Do(req)
	if err != nil {
		return fmt.Errorf("FAF's map vault didn't answer: %w", err)
	}
	defer resp.Body.Close()
	switch {
	case resp.StatusCode == http.StatusNotFound || resp.StatusCode == http.StatusForbidden:
		return fmt.Errorf("%s is %w", d.folder, errNotInVault)
	case resp.StatusCode != http.StatusOK:
		return fmt.Errorf("FAF's map vault answered %s", resp.Status)
	}
	if resp.ContentLength > maxMapArchive {
		return fmt.Errorf("the map's archive is %d MB, more than a map can be", resp.ContentLength>>20)
	}
	if resp.ContentLength > 0 {
		d.total.Store(resp.ContentLength)
	}
	// Room for the archive and about as much again unpacked, before anything is written.
	if resp.ContentLength > 0 {
		if err := c.makeRoom(3*resp.ContentLength, d.folder); err != nil {
			return err
		}
	}
	zipPath := filepath.Join(c.dir, "."+d.folder+".zip")
	defer os.Remove(zipPath)
	f, err := os.Create(zipPath)
	if err != nil {
		return err
	}
	n, err := io.Copy(f, &countingReader{r: io.LimitReader(resp.Body, maxMapArchive+1), n: &d.done})
	if cerr := f.Close(); err == nil {
		err = cerr
	}
	if err != nil {
		return fmt.Errorf("the download broke off after %d MB: %w", n>>20, err)
	}
	if n > maxMapArchive {
		return fmt.Errorf("the map's archive is more than %d MB", maxMapArchive>>20)
	}
	if d.total.Load() == 0 {
		d.total.Store(n)
	}
	folder, bytes, err := c.unpack(zipPath, d.folder)
	if err != nil {
		return err
	}
	now := time.Now()
	c.mu.Lock()
	c.index.Maps[strings.ToLower(folder)] = &CacheEntry{Folder: folder, Bytes: bytes, Downloaded: now, LastUsed: now}
	err = c.saveLocked()
	c.mu.Unlock()
	if err != nil {
		log.Printf("map cache: index not written: %v", err)
	}
	log.Printf("map cache: %s downloaded from FAF's vault (%d MB archive, %d MB unpacked) in %s", folder, n>>20, bytes>>20,
		time.Since(start).Round(100*time.Millisecond))
	_ = c.makeRoom(0, folder)
	if c.changed != nil {
		c.changed()
	}
	return nil
}

type countingReader struct {
	r io.Reader
	n *atomic.Int64
}

func (c *countingReader) Read(p []byte) (int, error) {
	n, err := c.r.Read(p)
	c.n.Add(int64(n))
	return n, err
}

// unpack checks the archive (one folder named like the map, nothing leaving it, a skirmish scenario at its top, sizes
// in bounds) and moves it into the cache folder; its folder's name and unpacked size.
func (c *vaultCache) unpack(zipPath, want string) (string, int64, error) {
	zr, err := zip.OpenReader(zipPath)
	if err != nil {
		return "", 0, fmt.Errorf("the map's archive doesn't open: %w", err)
	}
	defer zr.Close()
	if len(zr.File) > maxMapEntries {
		return "", 0, fmt.Errorf("the map's archive holds %d files", len(zr.File))
	}
	root := ""
	var total uint64
	var scenario *zip.File
	for _, f := range zr.File {
		name := strings.ReplaceAll(f.Name, `\`, "/")
		top, rest, nested := strings.Cut(name, "/")
		if !nested || top == "" {
			return "", 0, fmt.Errorf("the map's archive has %s outside its folder", f.Name)
		}
		if root == "" {
			root = top
		} else if !strings.EqualFold(top, root) {
			return "", 0, fmt.Errorf("the map's archive holds more than one folder (%s, %s)", root, top)
		}
		for _, part := range strings.Split(rest, "/") {
			if part == ".." || strings.ContainsAny(part, ":\x00") {
				return "", 0, fmt.Errorf("the map's archive entry %s would leave its folder", f.Name)
			}
		}
		if strings.HasPrefix(rest, "/") {
			return "", 0, fmt.Errorf("the map's archive entry %s would leave its folder", f.Name)
		}
		total += f.UncompressedSize64
		if total > maxMapUnpacked {
			return "", 0, fmt.Errorf("the map unpacks into more than %d MB", maxMapUnpacked>>20)
		}
		if !strings.Contains(rest, "/") && strings.HasSuffix(strings.ToLower(rest), "_scenario.lua") && scenario == nil {
			scenario = f
		}
	}
	if !strings.EqualFold(root, want) {
		return "", 0, fmt.Errorf("the archive's folder is %q, not %q", root, want)
	}
	if scenario == nil {
		return "", 0, fmt.Errorf("the archive has no %s/<name>_scenario.lua", root)
	}
	text, err := readZipFile(scenario, 4<<20)
	if err != nil {
		return "", 0, err
	}
	if m := reType.FindStringSubmatch(text); m != nil && m[1] != "skirmish" {
		return "", 0, fmt.Errorf("%s is a %s map; our servers host skirmish maps", root, strings.ReplaceAll(m[1], "_", " "))
	}
	if _, _, _, _, ok := parseScenario(text); !ok {
		return "", 0, fmt.Errorf("%s's scenario names no size or start spots", root)
	}
	part := filepath.Join(c.dir, "."+want+".part")
	_ = os.RemoveAll(part)
	var written int64
	for _, f := range zr.File {
		name := strings.ReplaceAll(f.Name, `\`, "/")
		_, rest, _ := strings.Cut(name, "/")
		if rest == "" || strings.HasSuffix(rest, "/") {
			continue
		}
		dst := filepath.Join(part, filepath.FromSlash(rest))
		if !strings.HasPrefix(dst, part+string(os.PathSeparator)) {
			_ = os.RemoveAll(part)
			return "", 0, fmt.Errorf("the map's archive entry %s would leave its folder", f.Name)
		}
		n, err := writeZipFile(f, dst, int64(maxMapUnpacked)-written)
		written += n
		if err != nil {
			_ = os.RemoveAll(part)
			return "", 0, err
		}
	}
	target := filepath.Join(c.dir, root)
	_ = os.RemoveAll(target)
	if err := os.Rename(part, target); err != nil {
		_ = os.RemoveAll(part)
		return "", 0, err
	}
	return root, written, nil
}

func readZipFile(f *zip.File, limit int64) (string, error) {
	r, err := f.Open()
	if err != nil {
		return "", err
	}
	defer r.Close()
	b, err := io.ReadAll(io.LimitReader(r, limit))
	return string(b), err
}

// writeZipFile writes one entry, at most limit bytes (an entry's stated size may lie).
func writeZipFile(f *zip.File, dst string, limit int64) (int64, error) {
	if err := os.MkdirAll(filepath.Dir(dst), 0o755); err != nil {
		return 0, err
	}
	r, err := f.Open()
	if err != nil {
		return 0, fmt.Errorf("the map's archive entry %s: %w", f.Name, err)
	}
	defer r.Close()
	out, err := os.Create(dst)
	if err != nil {
		return 0, err
	}
	n, err := io.Copy(out, io.LimitReader(r, limit+1))
	if cerr := out.Close(); err == nil {
		err = cerr
	}
	if err == nil && n > limit {
		err = fmt.Errorf("the map unpacks into more than %d MB", maxMapUnpacked>>20)
	}
	if err != nil {
		return n, fmt.Errorf("the map's archive entry %s: %w", f.Name, err)
	}
	return n, nil
}

// makeRoom removes least recently used maps until need more bytes fit under the cap; keep and maps in use stay. It
// fails when they can't make the room.
func (c *vaultCache) makeRoom(need int64, keep string) error {
	busy := c.inUseNow()
	c.mu.Lock()
	defer c.mu.Unlock()
	max := c.index.Settings.MaxBytes
	if need > max {
		return fmt.Errorf("the map needs %d MB and the server's map cache holds %d MB", need>>20, max>>20)
	}
	used := c.usedLocked()
	if used+need <= max {
		return nil
	}
	victims := c.evictableLocked(busy, keep)
	removed := false
	for _, e := range victims {
		if used+need <= max {
			break
		}
		if c.removeLocked(e, "to make room") {
			used -= e.Bytes
			removed = true
		}
	}
	if removed {
		_ = c.saveLocked()
		if c.changed != nil {
			go c.changed()
		}
	}
	if used+need > max {
		return fmt.Errorf("the server's map cache is full of maps in use (%d of %d MB)", used>>20, max>>20)
	}
	return nil
}

// evictableLocked is the cached maps that may go, least recently used first; the caller holds mu.
func (c *vaultCache) evictableLocked(busy map[string]bool, keep string) []*CacheEntry {
	var out []*CacheEntry
	for k, e := range c.index.Maps {
		if busy[k] || strings.EqualFold(k, keep) || c.running[k] != nil {
			continue
		}
		out = append(out, e)
	}
	sort.Slice(out, func(i, j int) bool {
		if !out[i].LastUsed.Equal(out[j].LastUsed) {
			return out[i].LastUsed.Before(out[j].LastUsed)
		}
		return out[i].Folder < out[j].Folder
	})
	return out
}

// removeLocked deletes one cached map from the disk and the index; the caller holds mu.
func (c *vaultCache) removeLocked(e *CacheEntry, why string) bool {
	if err := os.RemoveAll(filepath.Join(c.dir, e.Folder)); err != nil {
		log.Printf("map cache: can't remove %s: %v", e.Folder, err)
		return false
	}
	delete(c.index.Maps, strings.ToLower(e.Folder))
	log.Printf("map cache: removed %s (%d MB, last used %s) %s", e.Folder, e.Bytes>>20, e.LastUsed.UTC().Format(time.RFC3339), why)
	return true
}

// sweep marks the maps in use as used now, and removes those no game used for the age limit (and any over the cap).
func (c *vaultCache) sweep(now time.Time) {
	busy := c.inUseNow()
	c.mu.Lock()
	changed := false
	for k, e := range c.index.Maps {
		if busy[k] {
			e.LastUsed = now
			changed = true
		}
	}
	removed := false
	if days := c.index.Settings.MaxDays; days > 0 {
		limit := now.Add(-time.Duration(days) * 24 * time.Hour)
		for _, e := range c.evictableLocked(busy, "") {
			if e.LastUsed.Before(limit) && c.removeLocked(e, fmt.Sprintf("(unused for %d days)", days)) {
				removed = true
			}
		}
	}
	if changed || removed {
		_ = c.saveLocked()
	}
	c.mu.Unlock()
	if removed && c.changed != nil {
		c.changed()
	}
	_ = c.makeRoom(0, "")
}

func (c *vaultCache) run(stop <-chan struct{}) {
	t := time.NewTicker(time.Minute)
	defer t.Stop()
	for {
		c.sweep(time.Now())
		select {
		case <-stop:
			return
		case <-t.C:
		}
	}
}

func (c *vaultCache) view() CacheView {
	busy := c.inUseNow()
	c.mu.Lock()
	defer c.mu.Unlock()
	v := CacheView{Dir: c.dir, Settings: c.index.Settings, UsedBytes: c.usedLocked(), Maps: []CacheEntryView{}, Downloads: []DownloadView{}}
	for k, e := range c.index.Maps {
		v.Maps = append(v.Maps, CacheEntryView{CacheEntry: *e, InUse: busy[k]})
	}
	sort.Slice(v.Maps, func(i, j int) bool { return v.Maps[i].LastUsed.After(v.Maps[j].LastUsed) })
	for _, d := range c.running {
		v.Downloads = append(v.Downloads, d.view())
	}
	sort.Slice(v.Downloads, func(i, j int) bool { return v.Downloads[i].Folder < v.Downloads[j].Folder })
	return v
}

// remove is the operator's removal of one cached map; a map in use stays.
func (c *vaultCache) remove(id string) error {
	id = strings.ToLower(id)
	busy := c.inUseNow()
	c.mu.Lock()
	e, ok := c.index.Maps[id]
	if !ok {
		c.mu.Unlock()
		return fmt.Errorf("no map %q in the map cache", id)
	}
	if busy[id] {
		c.mu.Unlock()
		return fmt.Errorf("%s is in use by a lobby, a game or a queued request", e.Folder)
	}
	ok = c.removeLocked(e, "by the operator")
	_ = c.saveLocked()
	c.mu.Unlock()
	if !ok {
		return fmt.Errorf("can't remove %s", e.Folder)
	}
	if c.changed != nil {
		c.changed()
	}
	return nil
}

// setSettings changes the limits and applies them at once.
func (c *vaultCache) setSettings(s CacheSettings) error {
	if s.MaxBytes < 64<<20 {
		return errors.New("max_bytes is at least 64 MB")
	}
	if s.MaxDays < 0 || s.MaxDays > 3650 {
		return errors.New("max_days is 0 (no age limit) to 3650")
	}
	c.mu.Lock()
	c.index.Settings = s
	err := c.saveLocked()
	c.mu.Unlock()
	if err != nil {
		return err
	}
	log.Printf("map cache: up to %d MB, %s", s.MaxBytes>>20, ageText(s.MaxDays))
	c.sweep(time.Now())
	return nil
}

func ageText(days int) string {
	if days == 0 {
		return "no age limit"
	}
	return fmt.Sprintf("maps no game used for %d days removed", days)
}
