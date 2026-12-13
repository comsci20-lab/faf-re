package main

import (
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"sync"
	"testing"
	"time"
)

// A stand-in control service: counts registrations, checks the key and the body, answers a short heartbeat.
func TestRegistrationRenewsAndLeaves(t *testing.T) {
	const key = "operator-key-0123456789"
	var mu sync.Mutex
	posts, deletes := 0, 0
	var body map[string]any
	ctl := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		mu.Lock()
		defer mu.Unlock()
		if r.Header.Get("Authorization") != "Bearer "+key {
			w.WriteHeader(http.StatusUnauthorized)
			return
		}
		switch {
		case r.Method == http.MethodPost && r.URL.Path == "/api/v1/register/host":
			posts++
			body = map[string]any{}
			_ = json.NewDecoder(r.Body).Decode(&body)
			_, _ = w.Write([]byte(`{"ok":true,"name":"ext-1","heartbeat_seconds":0.05}`))
		case r.Method == http.MethodDelete && r.URL.Path == "/api/v1/register/host/ext-1":
			deletes++
			_, _ = w.Write([]byte(`{"ok":true}`))
		default:
			w.WriteHeader(http.StatusNotFound)
		}
	}))
	defer ctl.Close()

	reg := &registration{Control: ctl.URL + "/", Key: key, Name: "ext-1", URL: "https://host.example.org",
		Token: "host-admin-token-0123456789", Region: "eu", RTTEcho: "203.0.113.5:27180"}
	stop := make(chan struct{})
	done := make(chan struct{})
	go reg.run(stop, done)
	deadline := time.Now().Add(5 * time.Second)
	for {
		mu.Lock()
		n := posts
		mu.Unlock()
		if n >= 3 {
			break
		}
		if time.Now().After(deadline) {
			t.Fatalf("only %d registrations in 5 s with a 50 ms heartbeat", n)
		}
		time.Sleep(10 * time.Millisecond)
	}
	close(stop)
	<-done
	mu.Lock()
	defer mu.Unlock()
	if deletes != 1 {
		t.Errorf("left %d times, want 1", deletes)
	}
	want := map[string]any{"name": "ext-1", "url": "https://host.example.org", "token": "host-admin-token-0123456789",
		"region": "eu", "rtt_echo": "203.0.113.5:27180"}
	for k, v := range want {
		if body[k] != v {
			t.Errorf("body %s = %v, want %v", k, body[k], v)
		}
	}
	if _, leaked := body["Key"]; leaked {
		t.Error("the operator key went in the body")
	}
}

func TestRegistrationRefusedIsRetried(t *testing.T) {
	var mu sync.Mutex
	tries := 0
	ctl := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		mu.Lock()
		defer mu.Unlock()
		tries++
		w.WriteHeader(http.StatusConflict)
		_, _ = w.Write([]byte(`{"ok":false,"error":"host name ext-1 is taken by another operator"}`))
	}))
	defer ctl.Close()
	reg := &registration{Control: ctl.URL, Key: "operator-key-0123456789", Name: "ext-1", URL: "http://h", Region: "eu"}
	if _, err := reg.send(t.Context(), http.DefaultClient); err == nil {
		t.Fatal("a refusal read as registered")
	}
	mu.Lock()
	defer mu.Unlock()
	if tries != 1 {
		t.Fatalf("tries %d", tries)
	}
}
