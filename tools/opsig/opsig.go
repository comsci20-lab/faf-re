// Package opsig signs and checks requests between an operator's control service and the master server with an
// Ed25519 key the operator makes themselves. The master keeps only public keys, so a copy of its store can't be used
// to speak for an operator.
//
// A signed request carries
//
//	Authorization: Scfa-Sig key=<key id>,ts=<unix seconds>,nonce=<32 hex>,sig=<base64url of the signature>
//
// over the text
//
//	scfa-sig-v1\n<METHOD>\n<path with its query>\n<ts>\n<nonce>\n<hex SHA-256 of the body>
//
// The key id is the first 16 bytes of the SHA-256 of the raw public key, in hex. A checker refuses a time more than
// Skew away from its own clock and a nonce it has seen within that window.
package opsig

import (
	"bytes"
	"crypto/ed25519"
	"crypto/rand"
	"crypto/sha256"
	"crypto/x509"
	"encoding/base64"
	"encoding/hex"
	"encoding/pem"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"strconv"
	"strings"
	"time"
)

// Scheme is the Authorization scheme of a signed request.
const Scheme = "Scfa-Sig"

// Skew is how far a request's time may be from the checker's clock.
const Skew = 2 * time.Minute

// MaxBody is the largest body Sign and Verify read.
const MaxBody = 1 << 20

// KeyID is the id of a public key.
func KeyID(pub ed25519.PublicKey) string {
	sum := sha256.Sum256(pub)
	return hex.EncodeToString(sum[:16])
}

// FormatPublic writes a public key as "ed25519:<base64 of the raw key>", the form an operator gives the master.
func FormatPublic(pub ed25519.PublicKey) string {
	return "ed25519:" + base64.StdEncoding.EncodeToString(pub)
}

// ParsePublic reads FormatPublic's form.
func ParsePublic(s string) (ed25519.PublicKey, error) {
	rest, ok := strings.CutPrefix(strings.TrimSpace(s), "ed25519:")
	if !ok {
		return nil, errors.New(`a public key is "ed25519:<base64>"`)
	}
	raw, err := base64.StdEncoding.DecodeString(rest)
	if err != nil || len(raw) != ed25519.PublicKeySize {
		return nil, errors.New("the public key isn't 32 bytes of base64")
	}
	return ed25519.PublicKey(raw), nil
}

// Generate makes a key pair and returns the private key as PKCS#8 PEM.
func Generate() (ed25519.PrivateKey, []byte, error) {
	_, priv, err := ed25519.GenerateKey(rand.Reader)
	if err != nil {
		return nil, nil, err
	}
	der, err := x509.MarshalPKCS8PrivateKey(priv)
	if err != nil {
		return nil, nil, err
	}
	return priv, pem.EncodeToMemory(&pem.Block{Type: "PRIVATE KEY", Bytes: der}), nil
}

// ParsePrivate reads a PKCS#8 PEM Ed25519 private key.
func ParsePrivate(b []byte) (ed25519.PrivateKey, error) {
	blk, _ := pem.Decode(b)
	if blk == nil || blk.Type != "PRIVATE KEY" {
		return nil, errors.New("not a PEM PRIVATE KEY")
	}
	k, err := x509.ParsePKCS8PrivateKey(blk.Bytes)
	if err != nil {
		return nil, err
	}
	priv, ok := k.(ed25519.PrivateKey)
	if !ok {
		return nil, errors.New("the key isn't Ed25519")
	}
	return priv, nil
}

// LoadPrivate reads a private key file.
func LoadPrivate(path string) (ed25519.PrivateKey, error) {
	b, err := os.ReadFile(path)
	if err != nil {
		return nil, err
	}
	k, err := ParsePrivate(b)
	if err != nil {
		return nil, fmt.Errorf("%s: %w", path, err)
	}
	return k, nil
}

// IsPrivatePEM reports whether b looks like a PEM private key rather than a plain shared secret.
func IsPrivatePEM(b []byte) bool {
	return bytes.Contains(b, []byte("-----BEGIN PRIVATE KEY-----"))
}

func message(method, pathQuery, ts, nonce string, body []byte) []byte {
	sum := sha256.Sum256(body)
	return []byte("scfa-sig-v1\n" + method + "\n" + pathQuery + "\n" + ts + "\n" + nonce + "\n" + hex.EncodeToString(sum[:]))
}

func pathQuery(r *http.Request) string {
	if r.URL.RawQuery != "" {
		return r.URL.EscapedPath() + "?" + r.URL.RawQuery
	}
	return r.URL.EscapedPath()
}

// Sign sets the request's Authorization header. body is the request's body (nil for none); the caller sends the same
// bytes.
func Sign(r *http.Request, priv ed25519.PrivateKey, body []byte, now time.Time) {
	var nb [16]byte
	_, _ = rand.Read(nb[:])
	nonce := hex.EncodeToString(nb[:])
	ts := strconv.FormatInt(now.Unix(), 10)
	sig := ed25519.Sign(priv, message(r.Method, pathQuery(r), ts, nonce, body))
	r.Header.Set("Authorization", fmt.Sprintf("%s key=%s,ts=%s,nonce=%s,sig=%s", Scheme,
		KeyID(priv.Public().(ed25519.PublicKey)), ts, nonce, base64.RawURLEncoding.EncodeToString(sig)))
}

// Header is a parsed Authorization header.
type Header struct {
	Key   string
	TS    int64
	Nonce string
	Sig   []byte
}

// ParseHeader reads a signed request's Authorization header; ok is false when the request isn't signed this way.
func ParseHeader(v string) (h Header, ok bool, err error) {
	rest, found := strings.CutPrefix(v, Scheme+" ")
	if !found {
		return h, false, nil
	}
	for _, part := range strings.Split(rest, ",") {
		k, val, _ := strings.Cut(strings.TrimSpace(part), "=")
		switch k {
		case "key":
			h.Key = val
		case "ts":
			h.TS, err = strconv.ParseInt(val, 10, 64)
			if err != nil {
				return h, true, errors.New("ts isn't a number")
			}
		case "nonce":
			h.Nonce = val
		case "sig":
			if h.Sig, err = base64.RawURLEncoding.DecodeString(val); err != nil {
				return h, true, errors.New("sig isn't base64url")
			}
		}
	}
	if len(h.Key) != 32 || len(h.Nonce) != 32 || len(h.Sig) != ed25519.SignatureSize || h.TS == 0 {
		return h, true, errors.New("a signed request needs key, ts, nonce and sig")
	}
	return h, true, nil
}

// Verify checks a signed request against the key lookup gives for its key id and returns the body it read (the
// request's Body is replaced by a reader of the same bytes). seen records a nonce and reports whether it was seen
// before within Skew; nil skips that check.
func Verify(r *http.Request, now time.Time, lookup func(keyID string) (ed25519.PublicKey, error),
	seen func(nonce string) bool) (Header, []byte, error) {
	h, ok, err := ParseHeader(r.Header.Get("Authorization"))
	if !ok {
		return h, nil, errors.New("not a signed request")
	}
	if err != nil {
		return h, nil, err
	}
	if d := now.Sub(time.Unix(h.TS, 0)); d > Skew || d < -Skew {
		return h, nil, fmt.Errorf("the request's time is %s from ours (at most %s)", d.Round(time.Second), Skew)
	}
	pub, err := lookup(h.Key)
	if err != nil {
		return h, nil, err
	}
	var body []byte
	if r.Body != nil {
		body, err = io.ReadAll(io.LimitReader(r.Body, MaxBody+1))
		if err != nil {
			return h, nil, err
		}
		if len(body) > MaxBody {
			return h, nil, errors.New("body too large")
		}
		r.Body = io.NopCloser(bytes.NewReader(body))
	}
	if !ed25519.Verify(pub, message(r.Method, pathQuery(r), strconv.FormatInt(h.TS, 10), h.Nonce, body), h.Sig) {
		return h, nil, errors.New("the signature doesn't match")
	}
	if seen != nil && seen(h.Nonce) {
		return h, nil, errors.New("the request was sent before (nonce seen)")
	}
	return h, body, nil
}
