package main

import (
	"context"
	"encoding/base64"
	"encoding/json"
	"fmt"
	"io"
	"net/http"
	"net/http/httptest"
	"os"
	"strings"
	"sync"
	"testing"
)

// cloudFake records each call and answers from a handler.
type cloudFake struct {
	mu    sync.Mutex
	calls []string
	body  map[string]map[string]any // last body per "METHOD path"
	h     func(w http.ResponseWriter, r *http.Request, body map[string]any)
}

func (c *cloudFake) ServeHTTP(w http.ResponseWriter, r *http.Request) {
	b, _ := io.ReadAll(r.Body)
	var body map[string]any
	_ = json.Unmarshal(b, &body)
	c.mu.Lock()
	key := r.Method + " " + r.URL.Path
	c.calls = append(c.calls, key+"?"+r.URL.RawQuery+" auth="+r.Header.Get("Authorization")+r.Header.Get("X-Auth-Token"))
	c.body[key] = body
	c.mu.Unlock()
	w.Header().Set("Content-Type", "application/json")
	c.h(w, r, body)
}

func newCloudFake(t *testing.T, h func(w http.ResponseWriter, r *http.Request, body map[string]any)) (*cloudFake, string) {
	c := &cloudFake{body: map[string]map[string]any{}, h: h}
	srv := httptest.NewServer(c)
	t.Cleanup(srv.Close)
	return c, srv.URL
}

// TestScriptHelper is the operator's script when SCFA_SCRIPT_HELPER is set: it answers each op from its stdin.
func TestScriptHelper(t *testing.T) {
	if os.Getenv("SCFA_SCRIPT_HELPER") != "1" {
		t.Skip("the script provider's helper process")
	}
	var in map[string]any
	_ = json.NewDecoder(os.Stdin).Decode(&in)
	switch in["op"] {
	case "create":
		fmt.Printf(`{"vm":{"id":"s-1","name":%q,"ip":"192.0.2.4"}}`, in["name"])
	case "list":
		fmt.Printf(`{"vms":[{"id":"s-1","name":"scfa-eu-abc123","ip":"192.0.2.4","created":"2026-12-22T10:00:00Z"}],"tag":%q}`, in["tag"])
	case "delete":
		if in["id"] != "s-1" {
			fmt.Fprint(os.Stderr, "no such machine")
			os.Exit(3)
		}
		fmt.Print(`{}`)
	}
	os.Exit(0)
}

func TestScriptProvider(t *testing.T) {
	t.Setenv("SCFA_SCRIPT_HELPER", "1")
	s := &scriptProvider{cmd: []string{os.Args[0], "-test.run=^TestScriptHelper$"}}
	ctx := context.Background()
	vm, err := s.Create(ctx, testSpec)
	if err != nil || vm.ID != "s-1" || vm.Name != testSpec.Name || vm.Created.IsZero() {
		t.Fatalf("create: %+v %v", vm, err)
	}
	vms, err := s.List(ctx, testSpec.Tag)
	if err != nil || len(vms) != 1 || vms[0].IP != "192.0.2.4" {
		t.Fatalf("list: %+v %v", vms, err)
	}
	if err := s.Delete(ctx, "s-1"); err != nil {
		t.Fatal(err)
	}
	if err := s.Delete(ctx, "s-2"); err == nil || !strings.Contains(err.Error(), "no such machine") {
		t.Fatalf("a failing delete: %v", err)
	}
}

var testSpec = VMSpec{Name: "scfa-eu-abc123", UserData: "#!/bin/sh\necho hi\n", Tag: "scfa-plane=p1,region=eu",
	Region: RegionProvision{Region: "eu", Location: "hel1", ServerType: "cx22", Image: "123", SSHKeys: []string{"k1"}, Network: "net1"}}

func TestHetzner(t *testing.T) {
	c, base := newCloudFake(t, func(w http.ResponseWriter, r *http.Request, body map[string]any) {
		switch {
		case r.Method == http.MethodPost:
			_, _ = io.WriteString(w, `{"server":{"id":42,"name":"scfa-eu-abc123","status":"initializing","created":"2026-12-22T10:00:00+00:00","public_net":{"ipv4":{"ip":"198.51.100.7"}}}}`)
		case r.Method == http.MethodGet && r.URL.Query().Get("page") == "1":
			_, _ = io.WriteString(w, `{"servers":[{"id":42,"name":"a","status":"running","created":"2026-12-22T10:00:00+00:00","public_net":{"ipv4":{"ip":"198.51.100.7"}}}],"meta":{"pagination":{"next_page":2}}}`)
		case r.Method == http.MethodGet:
			_, _ = io.WriteString(w, `{"servers":[{"id":43,"name":"b","status":"running","created":"2026-12-22T10:00:00+00:00","public_net":{"ipv4":null}}],"meta":{"pagination":{"next_page":null}}}`)
		case r.Method == http.MethodDelete && strings.HasSuffix(r.URL.Path, "/404"):
			w.WriteHeader(404)
			_, _ = io.WriteString(w, `{"error":{"code":"not_found"}}`)
		default:
			_, _ = io.WriteString(w, `{"action":{"id":1}}`)
		}
	})
	h := newHetzner(ProviderConfig{API: base, token: "htoken"})
	ctx := context.Background()
	vm, err := h.Create(ctx, testSpec)
	if err != nil || vm.ID != "42" || vm.IP != "198.51.100.7" || vm.Created.IsZero() {
		t.Fatalf("create: %+v %v", vm, err)
	}
	b := c.body["POST /servers"]
	labels, _ := b["labels"].(map[string]any)
	if b["server_type"] != "cx22" || b["image"] != "123" || b["location"] != "hel1" || b["user_data"] != testSpec.UserData ||
		labels["scfa-plane"] != "p1" || labels["region"] != "eu" {
		t.Fatalf("create body: %v", b)
	}
	vms, err := h.List(ctx, testSpec.Tag)
	if err != nil || len(vms) != 2 || vms[1].IP != "" {
		t.Fatalf("list: %+v %v", vms, err)
	}
	if !strings.Contains(c.calls[1], "label_selector=") || !strings.Contains(c.calls[1], "auth=Bearer htoken") {
		t.Fatalf("list call: %s", c.calls[1])
	}
	if err := h.Delete(ctx, "42"); err != nil {
		t.Fatal(err)
	}
	if err := h.Delete(ctx, "404"); err != nil {
		t.Fatalf("deleting a gone machine: %v", err)
	}
}

func TestTimeweb(t *testing.T) {
	c, base := newCloudFake(t, func(w http.ResponseWriter, r *http.Request, body map[string]any) {
		switch {
		case r.Method == http.MethodPost:
			w.WriteHeader(201)
			_, _ = io.WriteString(w, `{"server":{"id":7,"name":"scfa-eu-abc123","comment":"scfa-plane=p1,region=eu","status":"installing","created_at":"2026-12-22T10:00:00Z","networks":[]}}`)
		case r.Method == http.MethodGet:
			_, _ = io.WriteString(w, `{"servers":[`+
				`{"id":7,"name":"scfa-eu-abc123","comment":"scfa-plane=p1,region=eu","status":"on","created_at":"2026-12-22T10:00:00Z","networks":[{"type":"public","ips":[{"type":"ipv6","ip":"2001:db8::1"},{"type":"ipv4","ip":"203.0.113.9","is_main":true}]}]},`+
				`{"id":8,"name":"someone-else","comment":"","status":"on","created_at":"2026-12-22T10:00:00Z","networks":[]},`+
				`{"id":9,"name":"scfa-eu-gone","comment":"scfa-plane=p1,region=eu","status":"removing","created_at":"2026-12-22T10:00:00Z","networks":[]}`+
				`],"meta":{"total":3}}`)
		default:
			w.WriteHeader(204)
		}
	})
	tw := newTimeweb(ProviderConfig{API: base, token: "ttoken"})
	ctx := context.Background()
	spec := testSpec
	spec.Region.ServerType = "2449"
	vm, err := tw.Create(ctx, spec)
	if err != nil || vm.ID != "7" {
		t.Fatalf("create: %+v %v", vm, err)
	}
	b := c.body["POST /api/v1/servers"]
	if b["preset_id"] != 2449.0 || b["os_id"] != 123.0 || b["cloud_init"] != spec.UserData || b["comment"] != spec.Tag ||
		b["availability_zone"] != "hel1" {
		t.Fatalf("create body: %v", b)
	}
	vms, err := tw.List(ctx, spec.Tag)
	if err != nil || len(vms) != 1 || vms[0].IP != "203.0.113.9" {
		t.Fatalf("list: %+v %v", vms, err)
	}
	if err := tw.Delete(ctx, "7"); err != nil {
		t.Fatal(err)
	}
	bad := spec
	bad.Region.ServerType = "cx22"
	if _, err := tw.Create(ctx, bad); err == nil {
		t.Fatal("a non-number preset was sent")
	}
}

func TestOpenStack(t *testing.T) {
	var base string
	c, base := newCloudFake(t, func(w http.ResponseWriter, r *http.Request, body map[string]any) {
		switch {
		case r.URL.Path == "/identity/v3/auth/tokens":
			w.Header().Set("X-Subject-Token", "ostoken")
			w.WriteHeader(201)
			_, _ = io.WriteString(w, `{"token":{"expires_at":"2099-01-01T00:00:00Z","catalog":[{"type":"compute","endpoints":[`+
				`{"interface":"public","region":"ru-9","url":"http://wrong"},{"interface":"public","region":"ru-3","url":"`+base+`/compute/v2.1"}]}]}}`)
		case r.Method == http.MethodPost:
			w.WriteHeader(202)
			_, _ = io.WriteString(w, `{"server":{"id":"uuid-1"}}`)
		case r.Method == http.MethodGet:
			_, _ = io.WriteString(w, `{"servers":[`+
				`{"id":"uuid-1","name":"scfa-eu-abc123","status":"ACTIVE","created":"2026-12-22T10:00:00Z","metadata":{"scfa-plane":"p1","region":"eu"},"addresses":{"net1":[{"addr":"10.0.0.5","version":4,"OS-EXT-IPS:type":"fixed"},{"addr":"203.0.113.20","version":4,"OS-EXT-IPS:type":"floating"}]}},`+
				`{"id":"uuid-2","name":"other","status":"ACTIVE","created":"2026-12-22T10:00:00Z","metadata":{},"addresses":{}}]}`)
		default:
			w.WriteHeader(204)
		}
	})
	ost := newOpenStack(ProviderConfig{AuthURL: base + "/identity/v3", Username: "u", password: "p", ProjectID: "proj", OSRegion: "ru-3"})
	ctx := context.Background()
	spec := testSpec
	spec.Region.VolumeGB = 20
	vm, err := ost.Create(ctx, spec)
	if err != nil || vm.ID != "uuid-1" || vm.Name != spec.Name {
		t.Fatalf("create: %+v %v", vm, err)
	}
	srv, _ := c.body["POST /compute/v2.1/servers"]["server"].(map[string]any)
	ud, _ := base64.StdEncoding.DecodeString(srv["user_data"].(string))
	bdm, _ := srv["block_device_mapping_v2"].([]any)
	if srv["flavorRef"] != "cx22" || string(ud) != spec.UserData || len(bdm) != 1 || srv["imageRef"] != nil || srv["key_name"] != "k1" {
		t.Fatalf("create body: %v", srv)
	}
	auth := c.body["POST /identity/v3/auth/tokens"]
	if !strings.Contains(mustJSON(auth), `"id":"proj"`) {
		t.Fatalf("auth body: %v", auth)
	}
	vms, err := ost.List(ctx, spec.Tag)
	if err != nil || len(vms) != 1 || vms[0].IP != "203.0.113.20" {
		t.Fatalf("list: %+v %v", vms, err)
	}
	if err := ost.Delete(ctx, "uuid-1"); err != nil {
		t.Fatal(err)
	}
	authCalls := 0
	for _, call := range c.calls {
		if strings.Contains(call, "/auth/tokens") {
			authCalls++
		} else if !strings.Contains(call, "auth=ostoken") {
			t.Errorf("call without the token: %s", call)
		}
	}
	if authCalls != 1 {
		t.Fatalf("token not reused: %d auth calls", authCalls)
	}
}
