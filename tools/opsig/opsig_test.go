package opsig

import (
	"bytes"
	"crypto/ed25519"
	"encoding/base64"
	"errors"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"
	"time"
)

func signed(t *testing.T, priv ed25519.PrivateKey, method, target string, body []byte, at time.Time) *http.Request {
	t.Helper()
	r := httptest.NewRequest(method, target, bytes.NewReader(body))
	Sign(r, priv, body, at)
	r.Body = httptestBody(body)
	return r
}

func httptestBody(b []byte) *nopBody { return &nopBody{bytes.NewReader(b)} }

type nopBody struct{ *bytes.Reader }

func (nopBody) Close() error { return nil }

func TestSignVerify(t *testing.T) {
	priv, pemBytes, err := Generate()
	if err != nil {
		t.Fatal(err)
	}
	back, err := ParsePrivate(pemBytes)
	if err != nil || !back.Equal(priv) {
		t.Fatalf("PEM round trip: %v", err)
	}
	pub := priv.Public().(ed25519.PublicKey)
	if p, err := ParsePublic(FormatPublic(pub)); err != nil || !p.Equal(pub) {
		t.Fatalf("public round trip: %v", err)
	}
	lookup := func(id string) (ed25519.PublicKey, error) {
		if id != KeyID(pub) {
			return nil, errors.New("unknown key")
		}
		return pub, nil
	}
	nonces := map[string]bool{}
	seen := func(n string) bool { old := nonces[n]; nonces[n] = true; return old }
	now := time.Unix(1_800_000_000, 0)
	body := []byte(`{"name":"eu-1"}`)

	r := signed(t, priv, http.MethodPost, "/api/v1/planes?x=1", body, now)
	if _, got, err := Verify(r, now, lookup, seen); err != nil || string(got) != string(body) {
		t.Fatalf("a good request: %v %q", err, got)
	}

	// The same request again is a replay.
	r2 := httptest.NewRequest(http.MethodPost, "/api/v1/planes?x=1", bytes.NewReader(body))
	r2.Header.Set("Authorization", r.Header.Get("Authorization"))
	if _, _, err := Verify(r2, now, lookup, seen); err == nil || !strings.Contains(err.Error(), "nonce") {
		t.Fatalf("a replay passed: %v", err)
	}

	cases := map[string]func() *http.Request{
		"changed body": func() *http.Request {
			r := signed(t, priv, http.MethodPost, "/api/v1/planes", body, now)
			r.Body = httptestBody([]byte(`{"name":"eu-2"}`))
			return r
		},
		"changed path": func() *http.Request {
			r := signed(t, priv, http.MethodPost, "/api/v1/planes", body, now)
			r.URL.Path = "/api/v1/admin"
			return r
		},
		"changed method": func() *http.Request {
			r := signed(t, priv, http.MethodPost, "/api/v1/planes", body, now)
			r.Method = http.MethodDelete
			return r
		},
		"old":    func() *http.Request { return signed(t, priv, http.MethodGet, "/a", nil, now.Add(-3*time.Minute)) },
		"future": func() *http.Request { return signed(t, priv, http.MethodGet, "/a", nil, now.Add(3*time.Minute)) },
		"other key": func() *http.Request {
			other, _, _ := Generate()
			return signed(t, other, http.MethodGet, "/a", nil, now)
		},
		"not signed": func() *http.Request {
			r := httptest.NewRequest(http.MethodGet, "/a", nil)
			r.Header.Set("Authorization", "Bearer abcdefabcdefabcdef")
			return r
		},
		"garbled": func() *http.Request {
			r := httptest.NewRequest(http.MethodGet, "/a", nil)
			r.Header.Set("Authorization", Scheme+" key=1,ts=x")
			return r
		},
	}
	for name, mk := range cases {
		if _, _, err := Verify(mk(), now, lookup, seen); err == nil {
			t.Errorf("%s: passed", name)
		}
	}
}

func TestIsPrivatePEM(t *testing.T) {
	_, p, _ := Generate()
	if !IsPrivatePEM(p) || IsPrivatePEM([]byte("0123456789abcdef0123")) {
		t.Fatal("IsPrivatePEM")
	}
	if _, err := ParsePublic("ed25519:AAAA"); err == nil {
		t.Fatal("a short key parsed")
	}
}

// TestFixedVector pins the signed text, the key id and the signature for one fixed key and request. The master keeps
// its own copy of this package with the same test and values: a change on either side fails here first.
func TestFixedVector(t *testing.T) {
	seed := make([]byte, ed25519.SeedSize)
	for i := range seed {
		seed[i] = byte(i)
	}
	priv := ed25519.NewKeyFromSeed(seed)
	pub := priv.Public().(ed25519.PublicKey)
	const (
		wantKey = "56475aa75463474c0285df5dbf2bcab7"
		wantPub = "ed25519:A6EHv/POEL4dcN0Y50vAmWfk1jCbpQ1fHdyGZBJVMbg="
		wantSig = "Wk8yHRsAcwkQLHsL9HbpmU5iyCPC1NlfkuyOqkhLIbw0z01Ng1VaRbgTPF_ycftwQesMVLfTzbhM8j4kGeWsDg"
		ts      = "1700000000"
		nonce   = "00112233445566778899aabbccddeeff"
	)
	body := []byte(`{"status":"active"}`)
	sig := base64.RawURLEncoding.EncodeToString(ed25519.Sign(priv, message("PUT", "/api/v1/planes/p1?wait=25", ts, nonce, body)))
	if KeyID(pub) != wantKey || FormatPublic(pub) != wantPub || sig != wantSig {
		t.Fatalf("key %s pub %s sig %s", KeyID(pub), FormatPublic(pub), sig)
	}
	r := httptest.NewRequest("PUT", "/api/v1/planes/p1?wait=25", bytes.NewReader(body))
	r.Header.Set("Authorization", "Scfa-Sig key="+wantKey+",ts="+ts+",nonce="+nonce+",sig="+wantSig)
	h, got, err := Verify(r, time.Unix(1700000000, 0), func(string) (ed25519.PublicKey, error) { return pub, nil }, func(string) bool { return false })
	if err != nil || h.Key != wantKey || !bytes.Equal(got, body) {
		t.Fatalf("verify: %q %q %v", h.Key, got, err)
	}
}
