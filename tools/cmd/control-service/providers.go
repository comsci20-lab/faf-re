package main

// The cloud providers behind Provider (provision.go): Hetzner Cloud, Timeweb Cloud, OpenStack (Selectel's cloud
// and others) and an operator's own script. Each needs create, list by the plane's tag, and delete.

import (
	"bytes"
	"context"
	"encoding/base64"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os/exec"
	"strconv"
	"strings"
	"sync"
	"time"
)

// apiClient is a JSON-over-HTTP client with a bearer token.
type apiClient struct {
	base  string
	token string
	http  *http.Client
}

func (c *apiClient) do(ctx context.Context, method, path string, body, out any, header map[string]string) (int, http.Header, error) {
	var rd io.Reader
	if body != nil {
		b, _ := json.Marshal(body)
		rd = bytes.NewReader(b)
	}
	target := path
	if !strings.HasPrefix(path, "http://") && !strings.HasPrefix(path, "https://") {
		target = c.base + path
	}
	req, err := http.NewRequestWithContext(ctx, method, target, rd)
	if err != nil {
		return 0, nil, err
	}
	if c.token != "" {
		req.Header.Set("Authorization", "Bearer "+c.token)
	}
	for k, v := range header {
		req.Header.Set(k, v)
	}
	if body != nil {
		req.Header.Set("Content-Type", "application/json")
	}
	resp, err := c.http.Do(req)
	if err != nil {
		return 0, nil, err
	}
	defer resp.Body.Close()
	b, _ := io.ReadAll(io.LimitReader(resp.Body, 4<<20))
	if resp.StatusCode >= 300 {
		return resp.StatusCode, resp.Header, fmt.Errorf("%s %s answered %d: %s", method, path, resp.StatusCode,
			strings.TrimSpace(string(b[:min(len(b), 300)])))
	}
	if out != nil && len(b) > 0 {
		if err := json.Unmarshal(b, out); err != nil {
			return resp.StatusCode, resp.Header, fmt.Errorf("%s %s: %w", method, path, err)
		}
	}
	return resp.StatusCode, resp.Header, nil
}

func parseTime(s string) time.Time {
	t, _ := time.Parse(time.RFC3339, s)
	return t
}

// --- Hetzner Cloud (https://docs.hetzner.cloud): labels carry the tag. ---

type hetzner struct{ c apiClient }

func newHetzner(pc ProviderConfig) *hetzner {
	return &hetzner{apiClient{base: strings.TrimRight(cmpOr(pc.API, "https://api.hetzner.cloud/v1"), "/"), token: pc.token,
		http: &http.Client{Timeout: 30 * time.Second}}}
}

// hetznerLabels turns "k=v,k2=v2" into labels; values Hetzner refuses (a comma) can't occur in our tags.
func tagMap(tag string) map[string]string {
	out := map[string]string{}
	for _, kv := range strings.Split(tag, ",") {
		k, v, _ := strings.Cut(kv, "=")
		out[k] = v
	}
	return out
}

type hetznerServer struct {
	ID        int64  `json:"id"`
	Name      string `json:"name"`
	Status    string `json:"status"`
	Created   string `json:"created"`
	PublicNet struct {
		IPv4 *struct {
			IP string `json:"ip"`
		} `json:"ipv4"`
	} `json:"public_net"`
}

func (s hetznerServer) vm() VM {
	vm := VM{ID: strconv.FormatInt(s.ID, 10), Name: s.Name, Status: s.Status, Created: parseTime(s.Created)}
	if s.PublicNet.IPv4 != nil {
		vm.IP = s.PublicNet.IPv4.IP
	}
	return vm
}

func (h *hetzner) Create(ctx context.Context, spec VMSpec) (VM, error) {
	body := map[string]any{"name": spec.Name, "server_type": spec.Region.ServerType, "image": spec.Region.Image,
		"user_data": spec.UserData, "labels": tagMap(spec.Tag), "start_after_create": true}
	if spec.Region.Location != "" {
		body["location"] = spec.Region.Location
	}
	if len(spec.Region.SSHKeys) > 0 {
		body["ssh_keys"] = spec.Region.SSHKeys
	}
	var out struct {
		Server hetznerServer `json:"server"`
	}
	if _, _, err := h.c.do(ctx, http.MethodPost, "/servers", body, &out, nil); err != nil {
		return VM{}, err
	}
	return out.Server.vm(), nil
}

func (h *hetzner) List(ctx context.Context, tag string) ([]VM, error) {
	sel := []string{}
	for k, v := range tagMap(tag) {
		sel = append(sel, k+"=="+v)
	}
	out := []VM{}
	for page := 1; page < 100; page++ {
		var doc struct {
			Servers []hetznerServer `json:"servers"`
			Meta    struct {
				Pagination struct {
					NextPage *int `json:"next_page"`
				} `json:"pagination"`
			} `json:"meta"`
		}
		q := url.Values{"label_selector": {strings.Join(sel, ",")}, "per_page": {"50"}, "page": {strconv.Itoa(page)}}
		if _, _, err := h.c.do(ctx, http.MethodGet, "/servers?"+q.Encode(), nil, &doc, nil); err != nil {
			return nil, err
		}
		for _, s := range doc.Servers {
			out = append(out, s.vm())
		}
		if doc.Meta.Pagination.NextPage == nil {
			break
		}
	}
	return out, nil
}

func (h *hetzner) Delete(ctx context.Context, id string) error {
	code, _, err := h.c.do(ctx, http.MethodDelete, "/servers/"+url.PathEscape(id), nil, nil, nil)
	if code == http.StatusNotFound {
		return nil // gone already
	}
	return err
}

// --- Timeweb Cloud (https://timeweb.cloud/api-docs): servers have no labels, so the comment carries the tag. ---

type timeweb struct{ c apiClient }

func newTimeweb(pc ProviderConfig) *timeweb {
	return &timeweb{apiClient{base: strings.TrimRight(cmpOr(pc.API, "https://api.timeweb.cloud"), "/"), token: pc.token,
		http: &http.Client{Timeout: 30 * time.Second}}}
}

type timewebServer struct {
	ID        int64  `json:"id"`
	Name      string `json:"name"`
	Comment   string `json:"comment"`
	Status    string `json:"status"`
	CreatedAt string `json:"created_at"`
	Networks  []struct {
		Type string `json:"type"`
		IPs  []struct {
			Type   string `json:"type"`
			IP     string `json:"ip"`
			IsMain bool   `json:"is_main"`
		} `json:"ips"`
	} `json:"networks"`
}

func (s timewebServer) vm() VM {
	vm := VM{ID: strconv.FormatInt(s.ID, 10), Name: s.Name, Status: s.Status, Created: parseTime(s.CreatedAt)}
	for _, n := range s.Networks {
		if n.Type != "public" {
			continue
		}
		for _, ip := range n.IPs {
			if ip.Type == "ipv4" && (vm.IP == "" || ip.IsMain) {
				vm.IP = ip.IP
			}
		}
	}
	return vm
}

func (t *timeweb) Create(ctx context.Context, spec VMSpec) (VM, error) {
	preset, err := strconv.Atoi(spec.Region.ServerType)
	if err != nil {
		return VM{}, fmt.Errorf("timeweb server_type is a preset id (a number), not %q", spec.Region.ServerType)
	}
	body := map[string]any{"name": spec.Name, "preset_id": preset, "cloud_init": spec.UserData, "comment": spec.Tag}
	if osID, err := strconv.Atoi(spec.Region.Image); err == nil {
		body["os_id"] = osID
	} else {
		body["image_id"] = spec.Region.Image
	}
	if spec.Region.Location != "" {
		body["availability_zone"] = spec.Region.Location
	}
	if len(spec.Region.SSHKeys) > 0 {
		ids := []int{}
		for _, k := range spec.Region.SSHKeys {
			if n, err := strconv.Atoi(k); err == nil {
				ids = append(ids, n)
			}
		}
		body["ssh_keys_ids"] = ids
	}
	var out struct {
		Server timewebServer `json:"server"`
	}
	if _, _, err := t.c.do(ctx, http.MethodPost, "/api/v1/servers", body, &out, nil); err != nil {
		return VM{}, err
	}
	return out.Server.vm(), nil
}

func (t *timeweb) List(ctx context.Context, tag string) ([]VM, error) {
	out := []VM{}
	for offset := 0; offset < 10000; {
		var doc struct {
			Servers []timewebServer `json:"servers"`
			Meta    struct {
				Total int `json:"total"`
			} `json:"meta"`
		}
		if _, _, err := t.c.do(ctx, http.MethodGet, "/api/v1/servers?limit=100&offset="+strconv.Itoa(offset), nil, &doc, nil); err != nil {
			return nil, err
		}
		for _, s := range doc.Servers {
			if s.Comment == tag && s.Status != "removing" && s.Status != "removed" {
				out = append(out, s.vm())
			}
		}
		offset += len(doc.Servers)
		if len(doc.Servers) == 0 || offset >= doc.Meta.Total {
			break
		}
	}
	return out, nil
}

func (t *timeweb) Delete(ctx context.Context, id string) error {
	code, _, err := t.c.do(ctx, http.MethodDelete, "/api/v1/servers/"+url.PathEscape(id), nil, nil, nil)
	if code == http.StatusNotFound {
		return nil
	}
	return err
}

// --- OpenStack (Selectel and others): Keystone v3 password auth, Nova servers; metadata carries the tag. ---

type openStack struct {
	pc   ProviderConfig
	http *http.Client

	mu      sync.Mutex
	token   string
	until   time.Time
	compute string
}

func newOpenStack(pc ProviderConfig) *openStack {
	return &openStack{pc: pc, http: &http.Client{Timeout: 30 * time.Second}}
}

// auth gets (or reuses) a project-scoped token and finds Nova's public endpoint.
func (o *openStack) auth(ctx context.Context) (apiClient, error) {
	o.mu.Lock()
	defer o.mu.Unlock()
	if o.token != "" && time.Now().Before(o.until) {
		return apiClient{base: o.compute, http: o.http}, nil
	}
	body := map[string]any{"auth": map[string]any{
		"identity": map[string]any{"methods": []string{"password"}, "password": map[string]any{"user": map[string]any{
			"name": o.pc.Username, "password": o.pc.password, "domain": map[string]any{"name": cmpOr(o.pc.UserDomain, "Default")}}}},
		"scope": map[string]any{"project": map[string]any{"id": o.pc.ProjectID}}}}
	var doc struct {
		Token struct {
			ExpiresAt string `json:"expires_at"`
			Catalog   []struct {
				Type      string `json:"type"`
				Endpoints []struct {
					Interface string `json:"interface"`
					Region    string `json:"region"`
					URL       string `json:"url"`
				} `json:"endpoints"`
			} `json:"catalog"`
		} `json:"token"`
	}
	c := apiClient{http: o.http}
	_, hdr, err := c.do(ctx, http.MethodPost, strings.TrimRight(o.pc.AuthURL, "/")+"/auth/tokens", body, &doc, nil)
	if err != nil {
		return apiClient{}, fmt.Errorf("keystone: %w", err)
	}
	o.token = hdr.Get("X-Subject-Token")
	if o.token == "" {
		return apiClient{}, errors.New("keystone gave no X-Subject-Token")
	}
	o.until = time.Now().Add(30 * time.Minute)
	if exp := parseTime(doc.Token.ExpiresAt); !exp.IsZero() && exp.Add(-5*time.Minute).Before(o.until) {
		o.until = exp.Add(-5 * time.Minute)
	}
	o.compute = strings.TrimRight(o.pc.ComputeURL, "/")
	if o.compute == "" {
		for _, s := range doc.Token.Catalog {
			if s.Type != "compute" {
				continue
			}
			for _, e := range s.Endpoints {
				if e.Interface == "public" && (o.pc.OSRegion == "" || e.Region == o.pc.OSRegion) {
					o.compute = strings.TrimRight(e.URL, "/")
				}
			}
		}
	}
	if o.compute == "" {
		return apiClient{}, errors.New("no public compute endpoint in the catalog (set compute_url or os_region)")
	}
	return apiClient{base: o.compute, http: o.http}, nil
}

func (o *openStack) call(ctx context.Context, method, path string, body, out any) (int, error) {
	c, err := o.auth(ctx)
	if err != nil {
		return 0, err
	}
	o.mu.Lock()
	tok := o.token
	o.mu.Unlock()
	code, _, err := c.do(ctx, method, path, body, out, map[string]string{"X-Auth-Token": tok})
	if code == http.StatusUnauthorized {
		o.mu.Lock()
		o.token = ""
		o.mu.Unlock()
	}
	return code, err
}

type novaServer struct {
	ID        string            `json:"id"`
	Name      string            `json:"name"`
	Status    string            `json:"status"`
	Created   string            `json:"created"`
	Metadata  map[string]string `json:"metadata"`
	Addresses map[string][]struct {
		Addr    string `json:"addr"`
		Version int    `json:"version"`
		Type    string `json:"OS-EXT-IPS:type"`
	} `json:"addresses"`
}

func (s novaServer) vm() VM {
	vm := VM{ID: s.ID, Name: s.Name, Status: s.Status, Created: parseTime(s.Created)}
	for _, addrs := range s.Addresses {
		for _, a := range addrs {
			if a.Version == 4 && (vm.IP == "" || a.Type == "floating") {
				vm.IP = a.Addr
			}
		}
	}
	return vm
}

func (o *openStack) Create(ctx context.Context, spec VMSpec) (VM, error) {
	r := spec.Region
	srv := map[string]any{"name": spec.Name, "flavorRef": r.ServerType, "metadata": tagMap(spec.Tag),
		"user_data": base64.StdEncoding.EncodeToString([]byte(spec.UserData))}
	if r.Location != "" {
		srv["availability_zone"] = r.Location
	}
	if r.Network != "" {
		srv["networks"] = []map[string]string{{"uuid": r.Network}}
	}
	if len(r.SSHKeys) > 0 {
		srv["key_name"] = r.SSHKeys[0]
	}
	if r.VolumeGB > 0 {
		srv["block_device_mapping_v2"] = []map[string]any{{"boot_index": 0, "uuid": r.Image, "source_type": "image",
			"destination_type": "volume", "volume_size": r.VolumeGB, "delete_on_termination": true}}
	} else {
		srv["imageRef"] = r.Image
	}
	var out struct {
		Server novaServer `json:"server"`
	}
	if _, err := o.call(ctx, http.MethodPost, "/servers", map[string]any{"server": srv}, &out); err != nil {
		return VM{}, err
	}
	vm := out.Server.vm()
	vm.Name, vm.Created = spec.Name, time.Now().UTC()
	return vm, nil
}

func (o *openStack) List(ctx context.Context, tag string) ([]VM, error) {
	want := tagMap(tag)
	var doc struct {
		Servers []novaServer `json:"servers"`
	}
	if _, err := o.call(ctx, http.MethodGet, "/servers/detail?limit=1000", nil, &doc); err != nil {
		return nil, err
	}
	out := []VM{}
	for _, s := range doc.Servers {
		match := true
		for k, v := range want {
			if s.Metadata[k] != v {
				match = false
			}
		}
		if match && s.Status != "DELETED" {
			out = append(out, s.vm())
		}
	}
	return out, nil
}

func (o *openStack) Delete(ctx context.Context, id string) error {
	code, err := o.call(ctx, http.MethodDelete, "/servers/"+url.PathEscape(id), nil, nil)
	if code == http.StatusNotFound {
		return nil
	}
	return err
}

// --- script: the operator's own command, for any other cloud. ---
//
// The command gets one JSON object on stdin: {"op":"create","name","region","location","server_type","image",
// "user_data","tag"} | {"op":"list","tag"} | {"op":"delete","id"}, and answers {"vm":{...}} | {"vms":[...]} | {} on
// stdout, or exits non-zero with the reason on stderr.

type scriptProvider struct{ cmd []string }

func (s *scriptProvider) run(ctx context.Context, in map[string]any, out any) error {
	b, _ := json.Marshal(in)
	cctx, cancel := context.WithTimeout(ctx, 2*time.Minute)
	defer cancel()
	c := exec.CommandContext(cctx, s.cmd[0], s.cmd[1:]...)
	c.Stdin = bytes.NewReader(b)
	var stdout, stderr bytes.Buffer
	c.Stdout, c.Stderr = &stdout, &stderr
	if err := c.Run(); err != nil {
		return fmt.Errorf("%s %s: %v: %s", s.cmd[0], in["op"], err, strings.TrimSpace(stderr.String()))
	}
	if out != nil {
		if err := json.Unmarshal(stdout.Bytes(), out); err != nil {
			return fmt.Errorf("%s %s answered no JSON: %w", s.cmd[0], in["op"], err)
		}
	}
	return nil
}

func (s *scriptProvider) Create(ctx context.Context, spec VMSpec) (VM, error) {
	var out struct {
		VM VM `json:"vm"`
	}
	r := spec.Region
	err := s.run(ctx, map[string]any{"op": "create", "name": spec.Name, "region": r.Region, "location": r.Location,
		"server_type": r.ServerType, "image": r.Image, "user_data": spec.UserData, "tag": spec.Tag}, &out)
	if err == nil && out.VM.ID == "" {
		err = errors.New("the script made no machine id")
	}
	if out.VM.Name == "" {
		out.VM.Name = spec.Name
	}
	if out.VM.Created.IsZero() {
		out.VM.Created = time.Now().UTC()
	}
	return out.VM, err
}

func (s *scriptProvider) List(ctx context.Context, tag string) ([]VM, error) {
	var out struct {
		VMs []VM `json:"vms"`
	}
	err := s.run(ctx, map[string]any{"op": "list", "tag": tag}, &out)
	return out.VMs, err
}

func (s *scriptProvider) Delete(ctx context.Context, id string) error {
	return s.run(ctx, map[string]any{"op": "delete", "id": id}, nil)
}
