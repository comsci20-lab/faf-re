//go:build linux

package main

import (
	"os/exec"
	"testing"
	"time"
)

// repin moves every thread of a running process, as the kernel then reports.
func TestRepinMovesARunningProcess(t *testing.T) {
	cmd := exec.Command("sleep", "30")
	if err := cmd.Start(); err != nil {
		t.Skip("no sleep: ", err)
	}
	defer func() { _ = cmd.Process.Kill(); _ = cmd.Wait() }()
	time.Sleep(50 * time.Millisecond)
	if err := repin(cmd.Process.Pid, []int{0}); err != nil {
		t.Fatal(err)
	}
	if got := allowedCPUs(cmd.Process.Pid); got != "0" {
		t.Fatalf("Cpus_allowed_list %q after the move to CPU 0", got)
	}
}
