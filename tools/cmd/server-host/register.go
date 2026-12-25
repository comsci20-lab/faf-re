package main

// Self-registration with a control service (docs/servers/CONTROL_SERVICE.md "Registration"): with --control and an operator
// key, the host registers itself under --control-name and registers again every heartbeat the service asks for, so the
// service follows it without the host being in its configuration. On stop it takes itself off.

import (
	"bytes"
	"context"
	"encoding/json"
	"fmt"
	"io"
	"log"
	"net/http"
	"os"
	"strings"
	"time"
)

// registration is what the host tells the control service about itself.
type registration struct {
	Control string `json:"-"` // the service's root URL
	Key     string `json:"-"` // the operator key
	Name    string `json:"name"`
	URL     string `json:"url"`   // where the service reaches this host's REST API
	Token   string `json:"token"` // this host's admin token
	Region  string `json:"region"`
	RTTEcho string `json:"rtt_echo,omitempty"`
}

func readKeyFile(path string) (string, error) {
	b, err := os.ReadFile(path)
	if err != nil {
		return "", err
	}
	key := strings.TrimSpace(string(b))
	if len(key) < 16 {
		return "", fmt.Errorf("%s holds fewer than 16 characters", path)
	}
	return key, nil
}

// send registers (or renews) once; it answers the heartbeat the service asks for.
func (r *registration) send(ctx context.Context, client *http.Client) (time.Duration, error) {
	body, _ := json.Marshal(r)
	req, err := http.NewRequestWithContext(ctx, http.MethodPost, strings.TrimRight(r.Control, "/")+"/api/v1/register/host",
		bytes.NewReader(body))
	if err != nil {
		return 0, err
	}
	req.Header.Set("Authorization", "Bearer "+r.Key)
	req.Header.Set("Content-Type", "application/json")
	resp, err := client.Do(req)
	if err != nil {
		return 0, err
	}
	defer resp.Body.Close()
	b, _ := io.ReadAll(io.LimitReader(resp.Body, 64<<10))
	var out struct {
		OK        bool    `json:"ok"`
		Error     string  `json:"error"`
		Heartbeat float64 `json:"heartbeat_seconds"`
	}
	_ = json.Unmarshal(b, &out)
	if resp.StatusCode != http.StatusOK || !out.OK {
		return 0, fmt.Errorf("%d: %s", resp.StatusCode, strings.TrimSpace(out.Error+" "+string(b[:min(len(b), 200)])))
	}
	return time.Duration(out.Heartbeat * float64(time.Second)), nil
}

// leave takes the host off the service's list.
func (r *registration) leave(client *http.Client) error {
	ctx, cancel := context.WithTimeout(context.Background(), 5*time.Second)
	defer cancel()
	req, err := http.NewRequestWithContext(ctx, http.MethodDelete,
		strings.TrimRight(r.Control, "/")+"/api/v1/register/host/"+r.Name, nil)
	if err != nil {
		return err
	}
	req.Header.Set("Authorization", "Bearer "+r.Key)
	resp, err := client.Do(req)
	if err != nil {
		return err
	}
	resp.Body.Close()
	if resp.StatusCode != http.StatusOK {
		return fmt.Errorf("answered %d", resp.StatusCode)
	}
	return nil
}

// run registers now and every heartbeat until stop closes, then leaves. A refusal or a service that doesn't answer is
// logged and tried again a heartbeat later (at first 15 s).
func (r *registration) run(stop <-chan struct{}, done chan<- struct{}) {
	defer close(done)
	client := &http.Client{Timeout: 10 * time.Second}
	beat := 15 * time.Second
	registered := false
	for {
		ctx, cancel := context.WithTimeout(context.Background(), 10*time.Second)
		next, err := r.send(ctx, client)
		cancel()
		switch {
		case err != nil:
			log.Printf("control service %s: registering as %s: %v", r.Control, r.Name, err)
			registered = false
		case !registered:
			log.Printf("control service %s: registered as %s (region %s, heartbeat %s)", r.Control, r.Name, r.Region, next)
			registered = true
		}
		if next > 0 {
			beat = next
		}
		select {
		case <-stop:
			if registered {
				if err := r.leave(client); err != nil {
					log.Printf("control service %s: leaving: %v", r.Control, err)
				}
			}
			return
		case <-time.After(beat):
		}
	}
}
