package main

import (
	"slices"
	"strings"
	"testing"
)

// Small games share one CPU while their worst 30 s add up to no more than shareBudget, the fullest CPU first; a CPU
// with a lobby that keeps its CPUs to itself, or one that would go over the budget, isn't shared.
func TestSmallGamesShareACPU(t *testing.T) {
	m := twoNodeMachine()
	m.share = map[string]float64{}
	first := place(m, PlanRequest{Players: 2, KM: 10, Cores: 1})
	if len(first.CPUs) != 1 || first.ShareCores != 0.144 || strings.Contains(codes(first), "shares_cpu") {
		t.Fatalf("the first small game: %+v %s", first, codes(first))
	}
	m.cpus[first.CPUs[0]].Lobbies = []string{"l1"}
	m.share["l1"] = first.ShareCores
	second := place(m, PlanRequest{Players: 2, KM: 10, Cores: 1})
	if !slices.Equal(second.CPUs, first.CPUs) || !strings.Contains(codes(second), "shares_cpu") || strings.Contains(codes(second), "shared_cpu") || !second.Fits {
		t.Fatalf("the second small game doesn't join the first: %+v %s", second, codes(second))
	}
	// Full: 0.144 + 0.8 is over the budget, so the next small game takes a free core.
	m.share["l1"] = 0.8
	if third := place(m, PlanRequest{Players: 2, KM: 10, Cores: 1}); slices.Equal(third.CPUs, first.CPUs) {
		t.Fatalf("a full CPU shared: %+v", third)
	}
	// A lobby that doesn't share keeps its CPU, and a game asking for two cores never shares.
	delete(m.share, "l1")
	if p := place(m, PlanRequest{Players: 2, KM: 10, Cores: 1}); slices.Equal(p.CPUs, first.CPUs) {
		t.Fatalf("an exclusive lobby's CPU shared: %+v", p)
	}
	m.share["l1"] = 0.144
	if p := place(m, PlanRequest{Players: 2, KM: 10, Cores: 2}); p.ShareCores != 0 || slices.Contains(p.CPUs, first.CPUs[0]) {
		t.Fatalf("a two-core game shares: %+v", p)
	}
	// A bigger game (3-5 players on a 20 km map: 0.665 worst) keeps its CPU, and a fixed core count above one isn't
	// moved later.
	if p := place(m, PlanRequest{Players: 4, KM: 20, Cores: 1}); p.ShareCores != 0 || slices.Equal(p.CPUs, first.CPUs) || !p.Movable {
		t.Fatalf("a 4-player 20 km game shares: %+v", p)
	}
	if p := place(m, PlanRequest{Players: 4, KM: 10}); p.ShareCores != 0.578 || !slices.Equal(p.CPUs, first.CPUs) {
		t.Fatalf("a 4-player 10 km game doesn't share: %+v", p)
	}
	if p := place(m, PlanRequest{Players: 8, KM: 20, Cores: 2}); p.Movable {
		t.Fatalf("a two-core game is movable: %+v", p)
	}
	// The fullest CPU that fits is taken first.
	m.cpus[5].Lobbies = []string{"l2", "l3"}
	m.share["l2"], m.share["l3"] = 0.3, 0.3
	if p := place(m, PlanRequest{Players: 2, KM: 10, Cores: 1}); !slices.Equal(p.CPUs, []int{5}) {
		t.Fatalf("not the fullest CPU: %+v", p)
	}
}

// A game made for 4 players that starts with 2 moves onto a CPU small games share; one whose CPUs were chosen by
// hand stays.
func TestStartedGameShrinksOntoASharedCPU(t *testing.T) {
	m := testManager(t)
	var moved [][]int
	repinProcess = func(pid int, cpus []int) error { moved = append(moved, cpus); return nil }
	t.Cleanup(func() { repinProcess = repin })
	seats := []Seat{{Kind: "human"}, {Kind: "human"}, {Kind: "human"}, {Kind: "human"}}
	m.mu.Lock()
	m.lobbies["l1"] = &Lobby{ID: "l1", State: "game", CPUs: []int{0}, ShareCores: 0.144, Seats: seats[:2], autoCPUs: true, done: make(chan struct{})}
	l2 := &Lobby{ID: "l2", State: "game", CPUs: []int{1}, ShareCores: 0.578, Seats: seats, autoCPUs: true, PID: 4242, done: make(chan struct{})}
	m.lobbies["l2"] = l2
	m.mu.Unlock()
	m.resize(l2, 2)
	if len(moved) != 1 || !slices.Equal(moved[0], []int{0}) || !slices.Equal(l2.CPUs, []int{0}) || l2.ShareCores != 0.144 || l2.Players != 2 ||
		!strings.Contains(codes(Plan{Warnings: l2.Warnings}), "resized") {
		t.Fatalf("moved %v, lobby CPUs %v share %.3f players %d warnings %+v", moved, l2.CPUs, l2.ShareCores, l2.Players, l2.Warnings)
	}
	// By hand: no move, whatever the players.
	l3 := &Lobby{ID: "l3", State: "game", CPUs: []int{1}, Seats: seats, PID: 4343, done: make(chan struct{})}
	m.mu.Lock()
	m.lobbies["l3"] = l3
	m.mu.Unlock()
	m.resize(l3, 2)
	if len(moved) != 1 || !slices.Equal(l3.CPUs, []int{1}) || l3.Players != 2 {
		t.Fatalf("a lobby on hand-picked CPUs moved: %v %v", moved, l3.CPUs)
	}
}
