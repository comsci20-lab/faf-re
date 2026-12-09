package main

import (
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"strconv"
	"strings"
	"time"
)

// A download goes on after the network fails, as the game's own downloads do (src/moho/app/ResumableDownload.cpp):
// it is written into a part file that keeps what came, a failed name lookup (DNS), a dropped or refused connection or
// a busy server (408, 429, 5xx) is tried again, and each try asks only for the rest (an HTTP Range request). Setup
// gives up only after downloadQuietTries tries in a row that brought nothing, waiting downloadRetryWait after the
// first and twice as long after each next one, up to downloadLongestWait (2, 4, 8, 16 s, then 30 s: about two and a
// half minutes without any connection). The part stays then, and the next run goes on from it. Tests make the waits
// instant.
const downloadQuietTries = 8

var downloadRetryWait = 2 * time.Second

const downloadLongestWait = 30 * time.Second

// statusError is an answer another try won't change (a 404, a 401), or one it may (passing: 408, 429, 5xx).
type statusError struct {
	code    int
	status  string
	passing bool
}

func (e *statusError) Error() string { return "the server answered " + e.status }

// errWrite: the part couldn't be written (a full disk); another try won't help.
var errWrite = errors.New("can't write the download")

// errBadChecksum: the whole file came but isn't what was listed; it is downloaded once more from the start.
var errBadChecksum = errors.New("the download doesn't match its checksum")

// fetchToPart downloads url into part, going on from what part holds. identity names what is downloaded (its
// checksum) and is kept beside the part in part+".id": a part of something else starts over. It returns how many
// bytes this try brought; progress, when given, is told the bytes so far and the whole size (0 when unknown).
func fetchToPart(url string, headers map[string]string, part, identity string, progress func(have, total int64)) (int64, error) {
	if old, _ := os.ReadFile(part + ".id"); string(old) != identity {
		os.Remove(part)
		if err := os.WriteFile(part+".id", []byte(identity), 0o644); err != nil {
			return 0, fmt.Errorf("%w: %v", errWrite, err)
		}
	}
	var have int64
	if st, err := os.Stat(part); err == nil {
		have = st.Size()
	}
	req, err := http.NewRequest(http.MethodGet, url, nil)
	if err != nil {
		return 0, err
	}
	for k, v := range headers {
		req.Header.Set(k, v)
	}
	req.Header.Set("User-Agent", "scfa-re-setup/"+version)
	if have > 0 {
		req.Header.Set("Range", fmt.Sprintf("bytes=%d-", have))
	}
	resp, err := httpClient.Do(req)
	if err != nil {
		return 0, err
	}
	defer resp.Body.Close()
	flags := os.O_TRUNC
	var total int64
	switch code := resp.StatusCode; {
	case code == http.StatusOK:
		have = 0 // the whole file: the server didn't take the range
		total = resp.ContentLength
	case code == http.StatusPartialContent:
		first, size, ok := contentRange(resp.Header.Get("Content-Range"))
		if !ok || first != have {
			os.Remove(part)
			return 0, errors.New("the server sent another part than asked for")
		}
		flags = os.O_APPEND
		total = size
	case code == http.StatusRequestedRangeNotSatisfiable:
		os.Remove(part) // the part is past the file's end: it starts over
		return 0, &statusError{code, resp.Status, true}
	default:
		return 0, &statusError{code, resp.Status, code == 408 || code == 429 || code >= 500}
	}
	if total < 0 {
		total = 0
	}
	out, err := os.OpenFile(part, os.O_CREATE|os.O_WRONLY|flags, 0o644)
	if err != nil {
		return 0, fmt.Errorf("%w: %v", errWrite, err)
	}
	defer out.Close()
	var got int64
	buf := make([]byte, 256<<10)
	for {
		n, rerr := resp.Body.Read(buf)
		if n > 0 {
			if _, werr := out.Write(buf[:n]); werr != nil {
				return got, fmt.Errorf("%w: %v", errWrite, werr)
			}
			got += int64(n)
			if progress != nil {
				progress(have+got, total)
			}
		}
		if rerr == io.EOF {
			break
		}
		if rerr != nil {
			return got, rerr
		}
	}
	if resp.ContentLength >= 0 && got < resp.ContentLength {
		return got, fmt.Errorf("the download broke off at %d of %d bytes", got, resp.ContentLength)
	}
	return got, out.Close()
}

// contentRange reads "bytes <first>-<last>/<size or *>": the first byte and the whole size (0 when unsaid).
func contentRange(s string) (first, size int64, ok bool) {
	rest, found := strings.CutPrefix(s, "bytes ")
	if !found {
		return 0, 0, false
	}
	span, whole, found := strings.Cut(rest, "/")
	from, _, found2 := strings.Cut(span, "-")
	if !found || !found2 {
		return 0, 0, false
	}
	first, err := strconv.ParseInt(from, 10, 64)
	if err != nil {
		return 0, 0, false
	}
	if whole != "*" {
		if size, err = strconv.ParseInt(whole, 10, 64); err != nil {
			return 0, 0, false
		}
	}
	return first, size, true
}

// removePart removes a part file and the identity kept beside it.
func removePart(part string) {
	os.Remove(part)
	os.Remove(part + ".id")
}

// worthAnotherTry: a network failure, a busy server or a damaged download, not a refusal or a full disk.
func worthAnotherTry(err error) bool {
	var status *statusError
	if errors.As(err, &status) {
		return status.passing
	}
	return !errors.Is(err, errTokenSpent) && !errors.Is(err, errWrite)
}

// downloadWait is the wait after `quiet` tries in a row without any data (0: right after data came).
func downloadWait(quiet int) time.Duration {
	wait := downloadRetryWait
	for i := 1; i < quiet && wait < downloadLongestWait; i++ {
		wait *= 2
	}
	return min(wait, downloadLongestWait)
}

// fetchPatiently runs try (one download try: the bytes it brought and why it failed) until it succeeds, gives up, or
// fails in a way another try won't change. A damaged download goes again once.
func fetchPatiently(what string, try func() (int64, error)) error {
	quiet, damaged := 0, 0
	for {
		got, err := try()
		if err == nil {
			return nil
		}
		if !worthAnotherTry(err) {
			return err
		}
		if errors.Is(err, errBadChecksum) {
			if damaged++; damaged == 2 {
				return err
			}
			quiet = 0
		} else if got > 0 {
			quiet = 0
		} else {
			quiet++
		}
		if quiet >= downloadQuietTries {
			return fmt.Errorf("%w (gave up after %d tries in a row that brought nothing; what came is kept and the "+
				"next run goes on from it)", err, quiet)
		}
		wait := downloadWait(quiet)
		if errors.Is(err, errBadChecksum) {
			fmt.Printf("\n    %s: %v; downloading it again from the start in %s...\n", what, err, wait)
		} else {
			fmt.Printf("\n    %s: %v; trying again in %s, going on from what came...\n", what, err, wait)
		}
		sleep(wait)
	}
}
