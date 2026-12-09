package main

// FAF's game files, for a computer without FAF's client. Setup signs in to FAF the way the game does (device code,
// src/online/FafAuth.cpp), hands the sign-in to the game (its game.token) and downloads the latest file list of
// FAF's featured mod "faf" into FAF's data folder in FAF's own layout (bin/, gamedata/, fa_path.lua), as FAF's
// client does before a game. FAF's lobby also wants what FAF's faf-uid program prints; the engine makes that itself
// (src/online/FafUid.cpp), so setup no longer puts faf-uid next to it, and removes a copy an older setup put there.

import (
	"crypto/md5"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"path/filepath"
	"strconv"
	"strings"
	"time"
)

// FAF's sign-in and API, the values the game uses (src/online/FafAuth.h, OnlineLauncher.cpp GameEndpoints); tests
// point them at a local server.
var (
	fafOAuth    = "https://hydra.faforever.com"
	fafAPI      = "https://api.faforever.com"
	fafClientID = "2e8808cf-5889-469b-b2c3-01f0cc58c4af"
	fafScopes   = "openid offline public_profile lobby" // the game's own (OnlineLauncher.cpp GameEndpoints)
)


// tokenDescription is the label the game seals its FAF sign-in under (OnlineLauncher.cpp GameEndpoints).
const tokenDescription = "scfa-re game login"

// sleep waits between sign-in polls and between download tries; tests make it instant.
var sleep = time.Sleep

// openPage opens the sign-in page in the default browser; tests open nothing (a browser they started would hold
// files in their temporary folders).
var openPage = openBrowser

// gameDataFolder is the game's own data folder (OnlineLauncher.cpp DataFolder): LOCALAPPDATA, else XDG_DATA_HOME,
// else ~/.local/share, then scfa-re/online. A build before 2026-12-08 kept it in faf-re/online: moved over the
// first time like the game does, and used where it is when it can't be moved.
func gameDataFolder() string {
	base := ""
	for _, name := range []string{"LOCALAPPDATA", "XDG_DATA_HOME"} {
		if v := os.Getenv(name); v != "" {
			base = v
			break
		}
	}
	if base == "" {
		home, _ := os.UserHomeDir()
		if home == "" {
			home = "."
		}
		base = filepath.Join(home, ".local", "share")
	}
	folder := filepath.Join(base, "scfa-re", "online")
	old := filepath.Join(base, "faf-re", "online")
	if _, err := os.Stat(folder); os.IsNotExist(err) {
		if info, err := os.Stat(old); err == nil && info.IsDir() {
			_ = os.MkdirAll(filepath.Dir(folder), 0o755)
			if os.Rename(old, folder) != nil {
				return old
			}
		}
	}
	return folder
}

// gameTokenFile is where the game keeps the FAF sign-in for FAF's own servers.
func gameTokenFile() string { return filepath.Join(gameDataFolder(), "game.token") }

func loadRefreshToken() string {
	sealed, err := os.ReadFile(gameTokenFile())
	if err != nil || len(sealed) == 0 {
		return ""
	}
	plain, err := openSecret(sealed)
	if err != nil {
		return ""
	}
	return plain
}

// saveRefreshToken seals the token as the game does, owner-only. FAF's sign-in hands out a new refresh token on
// every renewal and the old one stops working, so the newest one is always written back.
func saveRefreshToken(token string) error {
	sealed, err := sealSecret(token, tokenDescription)
	if err != nil {
		return err
	}
	file := gameTokenFile()
	if err := os.MkdirAll(filepath.Dir(file), 0o700); err != nil {
		return err
	}
	return os.WriteFile(file, sealed, 0o600)
}

// postForm sends a form to FAF's sign-in and returns its status and JSON answer.
func postForm(path string, values url.Values) (int, map[string]any, error) {
	req, err := http.NewRequest(http.MethodPost, fafOAuth+path, strings.NewReader(values.Encode()))
	if err != nil {
		return 0, nil, err
	}
	req.Header.Set("Content-Type", "application/x-www-form-urlencoded")
	req.Header.Set("Accept", "application/json")
	req.Header.Set("User-Agent", "scfa-re-setup/"+version)
	resp, err := httpClient.Do(req)
	if err != nil {
		return 0, nil, err
	}
	defer resp.Body.Close()
	body, _ := io.ReadAll(io.LimitReader(resp.Body, 1<<20))
	answer := map[string]any{}
	json.Unmarshal(body, &answer)
	return resp.StatusCode, answer, nil
}

func str(m map[string]any, key string) string {
	s, _ := m[key].(string)
	return s
}

func num(m map[string]any, key string, def float64) float64 {
	if v, ok := m[key].(float64); ok {
		return v
	}
	return def
}

// signIn returns a FAF access token: from the game's saved sign-in when it still renews, else by a device code the
// player approves on FAF's page.
func signIn() (string, error) {
	if refresh := loadRefreshToken(); refresh != "" {
		status, answer, err := postForm("/oauth2/token", url.Values{
			"grant_type": {"refresh_token"}, "refresh_token": {refresh}, "client_id": {fafClientID}})
		if err == nil && status == http.StatusOK && str(answer, "access_token") != "" {
			if next := str(answer, "refresh_token"); next != "" {
				if err := saveRefreshToken(next); err != nil {
					fmt.Printf("  The sign-in could not be saved for the game: %v\n", err)
				}
			}
			fmt.Println("  Signed in to FAF with the game's saved sign-in.")
			return str(answer, "access_token"), nil
		}
	}
	status, device, err := postForm("/oauth2/device/auth", url.Values{"client_id": {fafClientID}, "scope": {fafScopes}})
	if err != nil {
		return "", fmt.Errorf("FAF's sign-in can't be reached: %w", err)
	}
	if status != http.StatusOK || str(device, "device_code") == "" {
		return "", fmt.Errorf("FAF's sign-in answered %d", status)
	}
	page := str(device, "verification_uri_complete")
	if page == "" {
		page = str(device, "verification_uri")
	}
	fmt.Printf("\nSign in to FAF to download its game files. Open this page and approve the code %s:\n  %s\n",
		str(device, "user_code"), page)
	openPage(page)
	interval := time.Duration(max(1, int(num(device, "interval", 5)))) * time.Second
	until := time.Now().Add(time.Duration(num(device, "expires_in", 600)) * time.Second)
	for time.Now().Before(until) {
		sleep(interval)
		status, token, err := postForm("/oauth2/token", url.Values{
			"grant_type":  {"urn:ietf:params:oauth:grant-type:device_code"},
			"device_code": {str(device, "device_code")},
			"client_id":   {fafClientID}})
		if err != nil {
			continue // a dropped answer: ask again
		}
		if status == http.StatusOK && str(token, "access_token") != "" {
			if err := saveRefreshToken(str(token, "refresh_token")); err != nil {
				fmt.Printf("  The sign-in could not be saved for the game: %v\n", err)
			}
			fmt.Println("  Signed in to FAF.")
			return str(token, "access_token"), nil
		}
		switch why := str(token, "error"); why {
		case "authorization_pending":
		case "slow_down":
			interval += 5 * time.Second
		case "access_denied":
			return "", errors.New("the sign-in was declined on FAF's page")
		default:
			return "", fmt.Errorf("FAF's sign-in stopped: %s (answer %d)", why, status)
		}
	}
	return "", errors.New("the sign-in code ran out before it was approved; run setup again")
}

// apiGet reads one JSON:API document from FAF's API with the sign-in.
func apiGet(path, token string, v any) error {
	req, err := http.NewRequest(http.MethodGet, fafAPI+path, nil)
	if err != nil {
		return err
	}
	req.Header.Set("Accept", "application/vnd.api+json")
	req.Header.Set("Authorization", "Bearer "+token)
	req.Header.Set("User-Agent", "scfa-re-setup/"+version)
	resp, err := httpClient.Do(req)
	if err != nil {
		return err
	}
	defer resp.Body.Close()
	if resp.StatusCode != http.StatusOK {
		return fmt.Errorf("FAF's API answered %s", resp.Status)
	}
	return json.NewDecoder(io.LimitReader(resp.Body, 8<<20)).Decode(v)
}

// errTokenSpent is a download FAF's content server refused: the file's permission (hmacToken) ran out.
var errTokenSpent = errors.New("the download permission ran out")

// gameFile is one entry of FAF's file list of a featured mod.
type gameFile struct {
	Group, Name, MD5, URL, HmacParameter, HmacToken string
	Version                                         int
}

// plainName is a name that stays one path element.
func plainName(s string) bool {
	return s != "" && s != "." && s != ".." && !strings.ContainsAny(s, `/\:`)
}

// fetchFileList asks FAF's API for the files of featured mod `mod` at `version` ("latest" or a number), as
// LauncherUpdates.cpp ModFiles does.
func fetchFileList(token, mod, version string) ([]gameFile, error) {
	var mods struct {
		Data []struct {
			ID string `json:"id"`
		} `json:"data"`
	}
	if err := apiGet("/data/featuredMod?filter=technicalName=="+url.QueryEscape(mod)+"&page%5Bsize%5D=1", token, &mods); err != nil {
		return nil, fmt.Errorf("FAF's API didn't list the featured mod %s: %w", mod, err)
	}
	if len(mods.Data) == 0 {
		return nil, fmt.Errorf("FAF has no featured mod %s", mod)
	}
	var list struct {
		Data []struct {
			Attributes struct {
				Group         string `json:"group"`
				Name          string `json:"name"`
				MD5           string `json:"md5"`
				URL           string `json:"url"`
				CacheableURL  string `json:"cacheableUrl"`
				HmacParameter string `json:"hmacParameter"`
				HmacToken     string `json:"hmacToken"`
				Version       int    `json:"version"`
			} `json:"attributes"`
		} `json:"data"`
	}
	if err := apiGet("/featuredMods/"+url.PathEscape(mods.Data[0].ID)+"/files/"+url.PathEscape(version), token, &list); err != nil {
		return nil, fmt.Errorf("FAF's API didn't list %s %s's files: %w", mod, version, err)
	}
	var files []gameFile
	for _, item := range list.Data {
		a := item.Attributes
		f := gameFile{Group: a.Group, Name: a.Name, MD5: strings.ToLower(a.MD5), URL: a.CacheableURL,
			HmacParameter: a.HmacParameter, HmacToken: a.HmacToken, Version: a.Version}
		if f.URL == "" {
			f.URL = a.URL
		}
		if plainName(f.Group) && plainName(f.Name) && len(f.MD5) == 32 && f.URL != "" {
			files = append(files, f)
		}
	}
	if len(files) == 0 {
		return nil, fmt.Errorf("FAF lists no files of %s %s", mod, version)
	}
	return files, nil
}

// gameVersion is the version a file list makes up: its newest file's, as FAF's client counts it.
func gameVersion(files []gameFile) int {
	v := 0
	for _, f := range files {
		v = max(v, f.Version)
	}
	return v
}

// engineFile is a file the engine replaces: FAF's patched ForgedAlliance.exe and the libraries beside it.
func engineFile(name string) bool {
	n := strings.ToLower(name)
	return strings.HasSuffix(n, ".exe") || strings.HasSuffix(n, ".dll")
}

func fileMD5(path string) string {
	f, err := os.Open(path)
	if err != nil {
		return ""
	}
	defer f.Close()
	h := md5.New()
	if _, err := io.Copy(h, f); err != nil {
		return ""
	}
	return hex.EncodeToString(h.Sum(nil))
}

// downloadGameFiles brings FAF's data folder to `files`: a file already there with the right MD5 stays, any other
// is downloaded beside it and moved over it once its MD5 checks. It returns how many it downloaded.
func downloadGameFiles(fafData string, files []gameFile) (int, error) {
	fetched := 0
	for i, f := range files {
		if engineFile(f.Name) {
			continue
		}
		target := filepath.Join(fafData, f.Group, f.Name)
		if fileMD5(target) == f.MD5 {
			continue
		}
		if err := os.MkdirAll(filepath.Dir(target), 0o755); err != nil {
			return fetched, err
		}
		fmt.Printf("  %s/%s (%d of %d)\n", f.Group, f.Name, i+1, len(files))
		// A download that broke off (the network dropped, a failed name lookup, a busy server) goes on from where it
		// stopped (download.go); a spent download permission goes back to the caller, which asks for a fresh list and
		// goes on from the part too.
		if err := fetchPatiently(f.Name, func() (int64, error) { return downloadChecked(f, target) }); err != nil {
			return fetched, fmt.Errorf("%s: %w", f.Name, err)
		}
		fetched++
	}
	return fetched, nil
}

// downloadChecked is one try of f's download into target, through target+".scfa-re-part" (fetchToPart): the bytes it
// brought, and nil once the file is in place with the MD5 FAF lists. A spent download permission (403, 410) is
// errTokenSpent; the part stays for the try with a fresh one.
func downloadChecked(f gameFile, target string) (int64, error) {
	part := target + ".scfa-re-part"
	headers := map[string]string{}
	if f.HmacParameter != "" {
		headers[f.HmacParameter] = f.HmacToken
	}
	got, err := fetchToPart(f.URL, headers, part, "md5 "+f.MD5, nil)
	var status *statusError
	if errors.As(err, &status) && (status.code == http.StatusForbidden || status.code == http.StatusGone) {
		return got, fmt.Errorf("%w (the server answered %s)", errTokenSpent, status.status)
	}
	if err != nil {
		return got, err
	}
	if fileMD5(part) != f.MD5 {
		removePart(part)
		return got, fmt.Errorf("%w: it doesn't have the MD5 FAF lists", errBadChecksum)
	}
	if err := renameNew(part, target); err != nil {
		return got, err
	}
	os.Remove(part + ".id")
	return got, nil
}

// renameNew renames a file setup has just written. A virus scanner may hold a new file for a moment while it reads
// it, and Windows then refuses the rename, so it is tried for up to 5 seconds.
func renameNew(from, to string) error {
	until := time.Now().Add(5 * time.Second)
	for {
		err := os.Rename(from, to)
		if err == nil || time.Now().After(until) {
			return err
		}
		time.Sleep(100 * time.Millisecond)
	}
}

// luaQuote writes a Lua string with forward slashes, as FAF's client writes paths.
func luaQuote(s string) string {
	s = strings.ReplaceAll(filepath.ToSlash(s), `\`, `\\`)
	return `"` + strings.ReplaceAll(s, `"`, `\"`) + `"`
}

// writeFaPath writes fa_path.lua, which FAF's init file reads: the Forged Alliance folder and the vault, kept from
// the file when it has them, and the featured mod and version when `gameVersion` is known (0 keeps the file's).
func writeFaPath(s *system, mod string, gameVersion int) error {
	path := filepath.Join(s.fafData, "fa_path.lua")
	old, _ := os.ReadFile(path)
	var kept, versionLines []string
	has := map[string]bool{}
	for _, line := range strings.Split(strings.ReplaceAll(string(old), "\r\n", "\n"), "\n") {
		key, _, ok := strings.Cut(line, "=")
		if !ok {
			continue
		}
		switch k := strings.TrimSpace(key); k {
		case "fa_path":
			if s.faInstall != "" {
				continue // the folder the checks found, which may be the one this line names
			}
			fallthrough
		case "custom_vault_path", "ForceAffinity":
			kept = append(kept, line)
			has[k] = true
		case "GameType", "GameVersion", "ClientVersion":
			versionLines = append(versionLines, line)
		}
	}
	var lines []string
	if s.faInstall != "" {
		lines = append(lines, "fa_path = "+luaQuote(s.faInstall))
	} else if !has["fa_path"] {
		return errors.New("no Forged Alliance folder for fa_path.lua")
	}
	lines = append(lines, kept...)
	if !has["custom_vault_path"] {
		if docs := documentsFolder(); docs != "" {
			lines = append(lines, "custom_vault_path = "+luaQuote(filepath.Join(docs, "My Games", "Gas Powered Games", "Supreme Commander Forged Alliance")))
		}
	}
	if gameVersion > 0 {
		lines = append(lines, "GameType = "+luaQuote(mod), "GameVersion = "+luaQuote(strconv.Itoa(gameVersion)),
			"ClientVersion = "+luaQuote("scfa-re-setup "+version))
	} else {
		lines = append(lines, versionLines...)
	}
	return os.WriteFile(path, []byte(strings.Join(lines, "\n")+"\n"), 0o644)
}

// unfinishedName marks FAF's data folder while setup downloads into it: written before the first file, removed once
// every file and fa_path.lua are in place. Still there, an earlier download stopped part way (the network, the
// player closing setup): some files are new and others missing, and the next run downloads again.
const unfinishedName = ".scfa-re-setup-downloading"

// needGameFiles says why FAF's data folder can't start a game yet, or "" when it can.
func needGameFiles(fafData string) string {
	switch {
	case fileExists(filepath.Join(fafData, unfinishedName)):
		return "an earlier download of FAF's game files into " + fafData + " did not finish"
	case !fileExists(filepath.Join(fafData, "bin", "init_faf.lua")):
		return filepath.Join(fafData, "bin", "init_faf.lua") + " is missing"
	case countGlob(filepath.Join(fafData, "gamedata", "*.nx2")) == 0:
		return "no .nx2 files in " + filepath.Join(fafData, "gamedata")
	}
	return ""
}

// getGameFiles signs in to FAF, downloads the latest files of FAF's featured mod and writes fa_path.lua.
func getGameFiles(s *system) error {
	fmt.Println("\nFAF's game files:")
	token, err := signIn()
	if err != nil {
		return err
	}
	files, err := fetchFileList(token, "faf", "latest")
	if err != nil {
		return err
	}
	v := gameVersion(files)
	fmt.Printf("  FAF's game version %d: %d files; downloading those not on this computer yet...\n", v, len(files))
	unfinished := filepath.Join(s.fafData, unfinishedName)
	if err := os.MkdirAll(s.fafData, 0o755); err != nil {
		return err
	}
	if err := os.WriteFile(unfinished, []byte(strconv.Itoa(v)+"\n"), 0o644); err != nil {
		return err
	}
	fetched := 0
	for try := 1; ; try++ {
		n, err := downloadGameFiles(s.fafData, files)
		fetched += n
		if err == nil {
			break
		}
		// Each file's download permission is issued with the list and lasts a limited time; on a slow link it can run
		// out before the last file. A fresh list carries fresh ones, and the files already done stay.
		if !errors.Is(err, errTokenSpent) || try == 3 {
			return err
		}
		fmt.Println("  The download permission ran out; asking FAF for a fresh file list...")
		if files, err = fetchFileList(token, "faf", "latest"); err != nil {
			return err
		}
	}
	if err := writeFaPath(s, "faf", v); err != nil {
		return err
	}
	if err := os.Remove(unfinished); err != nil {
		return err
	}
	fmt.Printf("  Game version %d is in %s (%d file(s) downloaded).\n", v, s.fafData, fetched)
	return nil
}

// gameFilesStep downloads FAF's game files when they're missing (or `refresh` asks for the latest), else writes
// fa_path.lua when it doesn't name the Forged Alliance folder the checks found.
func gameFilesStep(s *system, refresh bool) error {
	if !s.noGameFiles && (s.needFiles != "" || refresh) {
		if err := getGameFiles(s); err != nil {
			return fmt.Errorf("FAF's game files: %w", err)
		}
		return nil
	}
	if s.needFaPath {
		if err := writeFaPath(s, "", 0); err != nil {
			return fmt.Errorf("fa_path.lua: %w", err)
		}
		fmt.Printf("\nfa_path.lua names %s.\n", s.faInstall)
	}
	return nil
}

// retiredUid are the names of FAF's faf-uid program an older setup put next to the engine and recorded in Extras.
var retiredUid = []string{"faf-uid.exe", "faf-uid"}

// dropRetiredUid removes the faf-uid an older setup put next to the engine (the engine makes the lobby's unique_id
// itself now) and returns Extras without it.
func dropRetiredUid(installDir string, extras []string) []string {
	var kept []string
	for _, f := range extras {
		if contains(retiredUid, f) {
			if err := os.Remove(filepath.Join(installDir, filepath.FromSlash(f))); err == nil {
				fmt.Printf("  Removed %s: the engine signs in to FAF's lobby without it.\n", f)
			}
			continue
		}
		kept = append(kept, f)
	}
	return kept
}
