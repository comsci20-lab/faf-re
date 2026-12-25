//! The model of docs/measurements/NETWORK_MEASUREMENTS.md ("The model"): a link, the copies each way of connecting sends of a
//! message, and what a player sees. Every function here is one formula of that section; the comments name it.

use crate::dist::{sample, Dist, Rng};
use serde_json::Value;

pub const BEAT_MS: f64 = 100.0;
pub const PAUSE_MS: f64 = 150.0;
/// How far the issue thread runs past the last beat run while it waits (SimDriver.cpp: 2000 ms of beats, at most 99).
pub const AHEAD_BEATS: usize = 20;
/// The bench report's lags: 50 to 1500 ms in steps of 25.
/// The quantiles a cell's distributions are reported at: 1 % to 99 % in steps of 1, then 99.5 and 99.9.
pub fn qs() -> Vec<f64> {
    let mut q: Vec<f64> = (1..=99).map(|i| i as f64 / 100.0).collect();
    q.extend([0.995, 0.999]);
    q
}

pub fn lags() -> Vec<f64> {
    (0..=58).map(|i| 50.0 + 25.0 * i as f64).collect()
}

/// Constants measured once, on the `lan` profile, and used everywhere else: the time a message spends in the
/// program's own threads and timers before and after the network (the bench's 1 ms loops, the connector's thread).
#[derive(Clone, Debug)]
pub struct Calib {
    pub eps_plain: f64,
    pub eps_channel: f64,
    pub eps_server: f64,
    /// The server's time from a tick's start to its view on the network (0 in the bench, measured in the lab).
    pub server_tick_ms: f64,
    /// Datagrams a second on the server's link besides the views (acks, keepalives): down to the client, and all the
    /// client sends up (its acks of the views, the orders, keepalives). Counted on the `lan` profile.
    pub server_extra_down: f64,
    pub client_up: f64,
}

impl Default for Calib {
    fn default() -> Self {
        Calib { eps_plain: 1.4, eps_channel: 1.4, eps_server: 1.0, server_tick_ms: 0.0, server_extra_down: 8.0, client_up: 14.5 }
    }
}

// --- The link -------------------------------------------------------------------------------------------------

#[derive(Clone, Debug, Default)]
pub struct Link {
    pub latency: f64,
    /// `fixed`: the part of `latency` without jitter (client-server in the lab: the server's own line), so the lab's
    /// netem floor at 0 ms applies to the home connections' share alone.
    pub fixed: f64,
    pub jitter: f64,
    pub loss: f64,
    pub burst: f64,
    pub bandwidth_kbps: f64,
    pub partitions: Vec<(f64, f64)>,
    /// netem's jitter table (values in standard deviations), for the lab's links: each home connection on the way adds
    /// d_h + sigma_h t, t drawn from the table, never below 0. Empty: the bench's uniform +- J.
    pub table: Vec<f64>,
    /// The jitter (sigma, ms) of each home connection a datagram crosses, when `table` is set; the latency is shared
    /// evenly between them.
    pub homes: Vec<f64>,
    /// Datagrams of other links that go through the same loss chain for each one of this link's (a home connection
    /// carries the traffic to every other player): the chain moves that much faster between two copies.
    pub share: f64,
    /// Datagrams may pass each other (netem delays each on its own); the bench's wire keeps their order.
    pub reorder: bool,
    /// The link is a libjuice ICE connection that checks consent (RFC 7675): the lab's native ICE, not the bench.
    pub consent: bool,
    /// With libjuice's consent_from_requests (net_NativeNetConsent 1): the peer's own checks renew consent too.
    pub consent_requests: bool,
    /// Our netlink's echo watchdog (Link.cpp, as FAF's Java adapter): the offerer of each link drops it after 10 s
    /// without an echo answer; the lab's native ICE. With `alive_data` any datagram from the peer counts.
    pub echo: bool,
    /// net_NativeNetAlive 1: any datagram from the peer keeps the link alive for the echo watchdog.
    pub alive_data: bool,
    /// Native ICE with the beat round: the acknowledgements ride in the beats' ordered stream (Server::stream_acks).
    /// `streamacks`, on by default with `ackround`; 0 gives the earlier model, beats alone in the stream.
    pub stream_acks: bool,
    /// ChannelConfig::reorderPersist on native ICE's channels (`reorderpersist`, 16 when read from a predict line as
    /// the game channel keeps the default; 0: the reordering allowance only grows, as in the lab's builds before
    /// 2026-12-07).
    pub reorder_persist: u32,
    /// The game's own beat round (CClientManagerImpl::EveryoneResponsiveSince): a beat runs once every player knows
    /// every other player has every player's beat, from their acks (CLIMSG_Ack) in the same streams; so two legs, the
    /// beat to B and B's ack on to the others. The lab's games; the bench sends beats alone.
    pub ack_round: bool,
}

/// netem's distribution table (iproute2's tc/<name>.dist): 4,096 values in units of 1/8192 of a standard deviation.
pub fn read_netem_table(path: &str) -> Vec<f64> {
    std::fs::read_to_string(path)
        .unwrap_or_else(|e| panic!("{}: {}", path, e))
        .lines()
        .filter(|l| !l.trim_start().starts_with('#'))
        .flat_map(|l| l.split_whitespace().filter_map(|x| x.parse::<f64>().ok()).collect::<Vec<_>>())
        .map(|v| v / 8192.0)
        .collect()
}

impl Link {
    /// The one-way delay's law: U(L - J, L + J) on the bench; on the lab's links the sum over the home connections
    /// crossed of max(0, L/h + sigma_h t), t from netem's table.
    pub fn one_way_dist(&self) -> Dist {
        if self.table.is_empty() || self.homes.is_empty() {
            let (lo, hi) = self.one_way();
            return Dist::uniform(lo, hi);
        }
        let per = (self.latency - self.fixed) / self.homes.len() as f64;
        let mut total: Option<Dist> = None;
        for &sigma in &self.homes {
            let mut d = Dist::empty();
            let w = 1.0 / self.table.len() as f64;
            for &t in &self.table {
                d.add_point((per + sigma * t).max(0.0), w);
            }
            total = Some(match total {
                None => d,
                Some(acc) => acc.convolve(&d),
            });
        }
        let total = total.unwrap();
        if self.fixed > 0.0 {
            let mut f = Dist::empty();
            f.add_point(self.fixed, 1.0);
            total.convolve(&f)
        } else {
            total
        }
    }

    /// The quickest one-way delay that still happens (the 0.5 % quantile): what a buffer measures lateness from.
    pub fn quickest(&self) -> f64 {
        if self.table.is_empty() || self.homes.is_empty() {
            self.one_way().0
        } else {
            self.one_way_dist().quantile(0.005)
        }
    }

    pub fn from_run(r: &Value) -> Link {
        let f = |k: &str| r.get(k).and_then(Value::as_f64).unwrap_or(0.0);
        let partitions = r
            .get("partitions")
            .and_then(Value::as_array)
            .map(|a| {
                a.iter()
                    .filter_map(|p| Some((p.get(0)?.as_f64()?, p.get(1)?.as_f64()?)))
                    .collect()
            })
            .unwrap_or_default();
        Link {
            latency: f("latency"),
            fixed: f("fixed").clamp(0.0, f("latency")),
            jitter: f("jitter"),
            loss: f("loss"),
            burst: f("burst").max(1.0),
            bandwidth_kbps: f("bandwidth"),
            partitions,
            table: r.get("netemtable").and_then(Value::as_str).map(read_netem_table).unwrap_or_default(),
            homes: match (r.get("sigma").and_then(Value::as_f64), r.get("homes").and_then(Value::as_f64)) {
                (Some(s), Some(h)) => vec![s; h as usize],
                _ => vec![],
            },
            share: r.get("share").and_then(Value::as_f64).unwrap_or(1.0).max(1.0),
            reorder: r.get("reorder").and_then(Value::as_f64).unwrap_or(0.0) != 0.0,
            consent: r.get("consent").and_then(Value::as_f64).unwrap_or(0.0) != 0.0,
            consent_requests: r.get("consentreq").and_then(Value::as_f64).unwrap_or(0.0) != 0.0,
            echo: r.get("echo").and_then(Value::as_f64).unwrap_or(0.0) != 0.0,
            alive_data: r.get("alivedata").and_then(Value::as_f64).unwrap_or(0.0) != 0.0,
            ack_round: r.get("ackround").and_then(Value::as_f64).unwrap_or(0.0) != 0.0,
            stream_acks: r.get("streamacks").and_then(Value::as_f64).map(|v| v != 0.0)
                .unwrap_or(r.get("ackround").and_then(Value::as_f64).unwrap_or(0.0) != 0.0),
            reorder_persist: r.get("reorderpersist").and_then(Value::as_f64).unwrap_or(16.0) as u32,
        }
    }

    /// Gilbert-Elliott (the bench's Wire::Lost): to good a = 1/b, to bad c = p a / (1 - p), lambda = 1 - a - c.
    pub fn lambda(&self) -> f64 {
        let p = self.loss.clamp(0.0, 0.999);
        if self.burst <= 1.0 || p <= 0.0 {
            return 0.0;
        }
        let a = 1.0 / self.burst;
        let c = p * a / (1.0 - p);
        1.0 - a - c
    }

    /// pi(dn) = p + (1 - p) lambda^dn: a datagram dn datagrams after a lost one is lost too.
    pub fn loss_after_loss(&self, dn: f64) -> f64 {
        let p = self.loss;
        if p <= 0.0 {
            return 0.0;
        }
        let l = self.lambda();
        if l <= 0.0 {
            return p;
        }
        p + (1.0 - p) * l.powf(dn.max(1.0))
    }

    /// P(n datagrams in a row all get through): (1 - p) (1 - c)^(n - 1), (1 - p)^n when losses are independent.
    pub fn none_lost(&self, n: f64) -> f64 {
        let p = self.loss.clamp(0.0, 0.999);
        if p <= 0.0 {
            return 1.0;
        }
        if self.burst <= 1.0 {
            return (1.0 - p).powf(n);
        }
        let c = p / self.burst / (1.0 - p);
        (1.0 - p) * (1.0 - c).powf((n - 1.0).max(0.0))
    }

    /// The one-way delay's range: L +- J, uniform.
    pub fn one_way(&self) -> (f64, f64) {
        ((self.latency - self.jitter).max(0.0), self.latency + self.jitter)
    }

    pub fn rtt(&self) -> f64 {
        2.0 * self.latency
    }

}

// --- Copies of a message -------------------------------------------------------------------------------------

/// When each copy of one message leaves, from the first (`at[0] = 0`), and how many datagrams the sender puts on the
/// same wire per millisecond (which decides how far apart in the loss chain two copies are).
#[derive(Clone, Debug)]
pub struct Copies {
    pub at: Vec<f64>,
    pub per_ms: f64,
}

impl Copies {
    /// How far apart in the loss chain two copies dt apart are: the datagrams sent between them (this link's and, on a
    /// shared home connection, the other links'), plus one.
    pub fn steps(&self, dt: f64, share: f64) -> f64 {
        self.per_ms * share * dt + 1.0
    }
}

/// D = h + t_K + delta: K is the first copy that gets through, P(K = k) = P(copies 0..k-1 lost) (1 - pi_k),
/// pi_0 = p and pi_k = pi(r (t_k - t_(k-1)) + 1) after that; delta ~ U(L - J, L + J).
pub fn delivery(link: &Link, c: &Copies, hold: f64) -> Dist {
    if link.reorder {
        return delivery_racing(link, c, hold);
    }
    let ow = link.one_way_dist();
    let mut d = Dist::empty();
    let mut lost_so_far = 1.0;
    for (k, &t) in c.at.iter().enumerate() {
        let lose = if k == 0 { link.loss } else { link.loss_after_loss(c.steps(t - c.at[k - 1], link.share)) };
        d.add_shifted(&ow, hold + t, lost_so_far * (1.0 - lose));
        lost_so_far *= lose;
    }
    d
}

/// When datagrams can pass each other, a message is in when its first copy to arrive is, lost or not the ones before:
///   F_D(x) = 1 - E[prod_k (1 - (1 - L_k) F_delta(x - h - t_k))],
/// L_k copy k's loss on the chain, worked out copy by copy over the chain's two states (lost, through):
///   alpha_k(lost) = alpha_(k-1)(lost) pi(n_k) + alpha_(k-1)(through) p (1 - lambda^n_k),
///   alpha_k(through) = [alpha_(k-1)(lost) (1 - pi(n_k)) + alpha_(k-1)(through) (1 - p (1 - lambda^n_k))]
///                      (1 - F_delta(x - h - t_k)),
/// P(not in by x) = alpha_K(lost) + alpha_K(through). A copy whose ack is back leaves no later than the message is in,
/// so the copies a sender skips don't change the first arrival.
fn delivery_racing(link: &Link, c: &Copies, hold: f64) -> Dist {
    let f = link.one_way_dist().cdf();
    let at = |x: usize, shift: f64| -> f64 {
        let k = (shift / crate::dist::STEP).round() as isize;
        let j = x as isize - k;
        if j < 0 { 0.0 } else { f[(j as usize).min(f.len() - 1)] }
    };
    let n = crate::dist::BINS;
    let p = link.loss;
    let lam = link.lambda();
    let mut lost: Vec<f64> = vec![p; n];
    let mut through: Vec<f64> = (0..n).map(|x| (1.0 - p) * (1.0 - at(x, hold + c.at[0]))).collect();
    for k in 1..c.at.len() {
        let steps = c.steps(c.at[k] - c.at[k - 1], link.share);
        let stay = link.loss_after_loss(steps);
        let fall = if p > 0.0 { p * (1.0 - lam.powf(steps)) } else { 0.0 };
        for x in 0..n {
            let (l, t) = (lost[x], through[x]);
            lost[x] = l * stay + t * fall;
            through[x] = (l * (1.0 - stay) + t * (1.0 - fall)) * (1.0 - at(x, hold + c.at[k]));
        }
    }
    let cdf: Vec<f64> = (0..n).map(|x| (1.0 - lost[x] - through[x]).clamp(0.0, 1.0)).collect();
    Dist::from_cdf(&cdf)
}

/// Copies sent on average: copy k leaves unless the ack of an earlier copy is back by t_k (the ack takes a round
/// trip plus the ack delay and is itself lost with probability p).
pub fn copies_sent(link: &Link, c: &Copies, ack_ms: f64) -> f64 {
    let mut first_ok = vec![0.0; c.at.len()]; // P(K = j)
    let mut lost_so_far = 1.0;
    for (k, &t) in c.at.iter().enumerate() {
        let lose = if k == 0 { link.loss } else { link.loss_after_loss(c.steps(t - c.at[k - 1], link.share)) };
        first_ok[k] = lost_so_far * (1.0 - lose);
        lost_so_far *= lose;
    }
    let mut total = 0.0;
    let mut lost_before = 1.0;
    for (k, &t) in c.at.iter().enumerate() {
        let mut sent = lost_before; // nothing has got through yet
        for j in 0..k {
            let back = c.at[j] + link.rtt() + ack_ms;
            // Got through as copy j: copy k leaves only if the ack isn't back yet, or if it and the acks of the
            // copies since were lost, p^(k - j).
            sent += first_ok[j] * if back > t { 1.0 } else { link.loss.powi((k - j) as i32) };
        }
        total += sent.min(1.0);
        lost_before -= first_ok[k];
    }
    total
}

// --- The setups ------------------------------------------------------------------------------------------------

#[derive(Clone, Debug)]
pub struct Shipped {
    pub send_delay: f64,
    pub flush: bool,
    pub fast: bool,
    pub fast_pings: f64,
    pub fast_ack: f64,
    pub ack_delay: f64,
    pub min_resend: f64,
    pub max_resend: f64,
    pub bias: f64,
    pub mult: f64,
    pub rate: f64,
    pub backlog: f64,
    /// Issue #529 (B2): each datagram sent once more this many ms after its first send, which a peer on any build
    /// drops as a repeat by its sequence number; 0: not at all (`net_DuplicateGapMs`, the model's name).
    pub dup_gap: f64,
}

#[derive(Clone, Debug)]
pub struct Channel {
    pub repeats: u32,
    pub gap: f64,
}

#[derive(Clone, Debug)]
pub struct Server {
    pub view: f64,
    pub spread: f64,
    /// The server's congestion window (on unless --no-congestion-control). Read for the record: the model has no window, since a
    /// view of up to 30 KB fits the window's 16 datagrams a round trip at the start and it only shrinks on losses
    /// that the resend timing already covers.
    #[allow(dead_code)]
    pub cc: bool,
    pub ack_delay: f64,
    /// The channels' least resend timeout (ChannelConfig::minRtoUs): the floor of the simulated timeout.
    pub min_rto: f64,
    pub interp: bool,
    pub adaptive: bool,
    pub floor: i32,
    pub max: i32,
    pub synth: i32,
    pub apm: f64,
    /// Datagrams a second from the server to this client when known (the lab's server log); else 10 n + extra.
    pub down_rate: Option<f64>,
    /// The channel's reliable repeats (ChannelConfig::reliableRepeats; native ICE: net_GameChannelRepeats) and the
    /// first gap (redundantRepeatUs; net_GameChannelRepeatMs): copy j of a new datagram at g (2^(j+1) - 1) while
    /// it is unacked. For the server's player links the row's srepeats (0 unless the row sets it, as the bench's
    /// client-server cells; the server itself repeats 2 times since 9 December, `--view-repeats`).
    pub repeats: u32,
    pub repeat_gap: f64,
    /// Issue #529: after each view the client doesn't read its socket for this long (it decodes the view on the
    /// thread that reads; the lab's test player 15 ms early in a game, 60-80 ms later); what arrives meanwhile is seen,
    /// and acknowledged, when it ends. 0: read at once (the link's own thread, `net_ServerLinkThread`).
    pub read_block: f64,
    /// Issue #529: ChannelConfig::reorderPersist: after this many datagrams counted lost with none spurious, the
    /// reordering allowance goes back to its start. 0: it only grows (the server before the fix).
    pub reorder_persist: u32,
    /// Issue #529: the sim's full Lua collection every 70th tick (SimTick.cpp, the shipped cycle) runs before the
    /// beat's views are taken, so that beat's view leaves this many ms late (`servergc`; the lab's 4-player AI game:
    /// about 55 ms early on, 105-110 ms from minute 8), and the next one `servergcnext` ms late. 0: no collection.
    pub gc_ms: f64,
    pub gc_next_ms: f64,
    /// `servergcspread`: each collection's delay is lognormal with median `servergc` and this sigma (S2: 0.15 in
    /// the first 5 minutes, 0.24-0.38 later); 0: always `servergc`. The next beat's scales with it.
    pub gc_spread: f64,
    /// `servergclist=a:b:c:d,...`: a game's own collections in order, how late each one's beat and the beats after
    /// it left (ms), replayed in turn and over again; in place of `servergc`, `servergcnext` and `servergcspread`.
    pub gc_list: Vec<Vec<f64>>,
    /// `viewlist=a,b,...`: the game's mean view size (bytes) minute by minute, in place of `view` for the views drawn
    /// beat by beat, replayed in turn and over again. The server's views grow as a game goes on (5 KB/s a player in
    /// minute 2 to 57 KB/s in minute 10 of the lab's 4-player games), and a view of more datagrams is more often hit.
    pub view_list: Vec<f64>,
    /// `timeoutcopy=g` (ms): the server copies each range it resends after a resend timeout once, g ms after the
    /// resend, unless acked by then (`--timeout-copy-ms`, 20 by default since 8 December); 0: none.
    pub timeout_copy: f64,
    /// `beat=s`: the share of ticks whose beat message (ServerNet's ESeatMessage::Beat, unreliable) goes in a datagram
    /// of its own, which the player acknowledges: 0.97 for the game server (lab link lines, C-131), 0 for a bench row
    /// run with `beatmsg=none` and for the lockstep links, which have no such message.
    pub beat: f64,
    /// `ackonly=r` (a second): on a link with the beat message, the server's ack-only datagrams, which the player does
    /// not acknowledge: 3.15 a second in the lab (939-954 in 300 s per player, C-131); a bench row gives its own count.
    /// With the beat, these and the beats are the link's other datagrams: what the measured rate holds beyond them is
    /// resends, which the model makes itself (C-139).
    pub ack_only: f64,
    /// Lockstep on native ICE only: the other players' acknowledgements on this link, each a reliable message in the
    /// same ordered stream as the beats (`CClientBase`: a client acks a peer's beat when that beat is queued, to every
    /// other client). This many per beat, each written when one other player's previous beat reaches the sender: a
    /// one-way delay after that beat left, plus the channel's repeat schedule for each copy lost on the way. A beat is
    /// handed on only after every message sent before it, so a lost acknowledgement holds the beat behind it; one that
    /// waits for the send delay when the next beat leaves goes in the beat's own datagram (`stream_hold`).
    /// 0: none (client-server; the earlier lockstep model).
    pub stream_acks: u32,
    /// How long a written message waits for others before it leaves (net_SendDelay; CNetUDPConnection::Write sets
    /// the send time once, at the first message). A beat flushes at once (net_FlushBeats), taking whatever waits with
    /// it in one datagram; acknowledgements that leave on the timer leave together, one datagram for all of them.
    pub stream_hold: f64,
    /// Datagrams a second that share this link's download loss chain but belong to other channels (native ICE: the
    /// sender's datagrams to its other peers through the same home line). They move the chain and nothing else: this
    /// channel's receiver never acknowledges them, so they find none of its losses.
    pub foreign_rate: f64,
    /// Native ICE with losses in runs: the four lines a link crosses (sender's upload, receiver's download, and back:
    /// receiver's upload, sender's download), shared with the other links on them; None: one chain per wire.
    pub lines: Option<[LineLoss; 4]>,
}

/// One home line's loss in one direction over time, shared by every link that crosses it: netem's Gilbert-Elliott
/// chain stepped once per `slot_ms` (about the time between two datagrams on that line), so a run of losses on a
/// player's line hits its links to every other player together, as in the lab. Used where losses come in runs; with
/// independent losses which datagram shares a line changes nothing.
#[derive(Clone)]
pub struct LineLoss {
    pub slot_ms: f64,
    pub bad: std::sync::Arc<Vec<bool>>,
}

impl std::fmt::Debug for LineLoss {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "LineLoss({} slots of {:.1} ms)", self.bad.len(), self.slot_ms)
    }
}

impl LineLoss {
    pub fn new(p: f64, burst: f64, slot_ms: f64, ms: f64, seed: u64) -> LineLoss {
        let mut rng = Rng::new(seed);
        let (to_good, to_bad) = (1.0 / burst.max(1.0), p / burst.max(1.0) / (1.0 - p).max(1e-9));
        let mut bad = rng.unit() < p;
        let bad: Vec<bool> = (0..(ms / slot_ms).ceil() as usize + 2)
            .map(|_| {
                bad = if bad { rng.unit() >= to_good } else { rng.unit() < to_bad };
                bad
            })
            .collect();
        LineLoss { slot_ms, bad: std::sync::Arc::new(bad) }
    }
    pub fn at(&self, t: f64) -> bool {
        let i = ((t.max(0.0) / self.slot_ms) as usize).min(self.bad.len() - 1);
        self.bad[i]
    }
}

/// Datagrams a second one native ICE link sends in a 4-player game: the beats, the game's acknowledgements, their
/// routine copies and the channel's own acknowledgements. Measured, not derived: the lab's link counters (link-*.csv
/// `sent`) gave 101-112 a link, median 105-108, in every sweep game from 8 to 20 % loss and on the bursty networks.
/// It sets how long a run of losses lasts on a home line (LineLoss), which decides whether it outlasts a 30 ms copy.
pub const NATIVE_LINK_DATAGRAMS_PER_S: f64 = 106.0;

/// Ticks between the sim's full Lua collections (SimTick.cpp: `mCurTick % 70`).
pub const GC_EVERY_BEATS: usize = 70;

#[derive(Clone, Debug)]
pub enum Setup {
    Shipped(Shipped),
    Channel(Channel, Shipped),
    Server(Server),
}

fn convar(r: &Value, name: &str, default: f64) -> f64 {
    r.get("convars")
        .and_then(|c| c.get(name))
        .and_then(|v| v.as_str().and_then(|s| s.parse().ok()).or_else(|| v.as_f64()))
        .unwrap_or(default)
}

impl Setup {
    /// The setup a bench run used, from its JSON line (carrier, flush and console variables; the engine's defaults
    /// for anything not set).
    pub fn from_run(r: &Value) -> Option<Setup> {
        let carrier = r.get("carrier")?.as_str()?;
        let shipped = Shipped {
            send_delay: convar(r, "net_SendDelay", 25.0),
            flush: r.get("flush").and_then(Value::as_f64).unwrap_or(0.0) != 0.0,
            fast: convar(r, "net_FastRetransmit", 1.0) != 0.0,
            fast_pings: convar(r, "net_FastResendPings", 1.15),
            fast_ack: convar(r, "net_FastAckDelay", 5.0),
            ack_delay: convar(r, "net_AckDelay", 25.0),
            min_resend: convar(r, "net_MinResendDelay", 100.0),
            max_resend: convar(r, "net_MaxResendDelay", 1000.0),
            bias: convar(r, "net_ResendDelayBias", 25.0),
            mult: convar(r, "net_ResendPingMultiplier", 1.0),
            rate: convar(r, "net_MaxSendRate", 65536.0),
            backlog: convar(r, "net_MaxBacklog", 65536.0),
            dup_gap: convar(r, "net_DuplicateGapMs", 20.0),
        };
        match carrier {
            "plain" => Some(Setup::Shipped(shipped)),
            "channel" => Some(Setup::Channel(
                Channel {
                    repeats: convar(r, "net_GameChannelRepeats", 5.0) as u32,
                    gap: convar(r, "net_GameChannelRepeatMs", 30.0),
                },
                shipped,
            )),
            "server" => {
                let f = |k: &str, d: f64| r.get(k).and_then(Value::as_f64).unwrap_or(d);
                let i = r.get("interp");
                let g = |k: &str, d: f64| i.and_then(|x| x.get(k)).and_then(Value::as_f64).unwrap_or(d);
                Some(Setup::Server(Server {
                    view: f("view", 1000.0),
                    spread: f("viewspread", 0.5),
                    cc: f("cc", 0.0) != 0.0,
                    ack_delay: f("ackdelay", 10.0),
                    min_rto: f("minrto", 50.0),
                    interp: g("enabled", 1.0) != 0.0,
                    adaptive: g("adaptive", 1.0) != 0.0,
                    floor: g("floor", 1.0) as i32,
                    max: g("max", 10.0) as i32,
                    synth: g("synth", 2.0) as i32,
                    apm: f("apm", 120.0),
                    down_rate: r.get("downrate").and_then(Value::as_f64),
                    // B6 (issue #529): the server channel's reliable repeats, srepeats (0 when the row doesn't set it,
                    // as the bench's own default) and srepeatgap, the first gap in ms.
                    repeats: f("srepeats", 0.0) as u32,
                    repeat_gap: f("srepeatgap", 30.0),
                    read_block: f("readblock", 0.0),
                    // ChannelConfig::reorderPersist, the server's default (--reorder-persist); 0: the allowance only grows,
                    // as in the lab games before 2026-12-07.
                    reorder_persist: f("reorderpersist", 16.0) as u32,
                    gc_ms: f("servergc", 0.0),
                    gc_next_ms: f("servergcnext", 0.0),
                    stream_acks: 0,
                    stream_hold: 0.0,
                    foreign_rate: 0.0,
                    lines: None,
                    gc_spread: f("servergcspread", 0.0),
                    gc_list: r
                        .get("servergclist")
                        .and_then(Value::as_str)
                        .map(|t| {
                            t.split(',')
                                .map(|p| p.split(':').filter_map(|v| v.trim().parse().ok()).collect::<Vec<f64>>())
                                .filter(|v| !v.is_empty())
                                .collect()
                        })
                        .unwrap_or_default(),
                    timeout_copy: f("timeoutcopy", f("tcopy", 0.0)), // the bench row's tcopy; rows before it had none
                    // A bench row's beatmsg (0 none, 1 before the view, 2 after it); bench rows before it (they all
                    // carry "partitions") had none. A lab game's server sends it: `beat`, 0.97 by default.
                    beat: match r.get("beatmsg").and_then(Value::as_f64) {
                        Some(m) if m == 0.0 => 0.0,
                        Some(_) => 1.0,
                        None if r.get("partitions").is_some() => 0.0,
                        None => f("beat", 0.97),
                    },
                    // A bench row's own ack-only count (its server channel's, or sent - acked - lost before it was printed).
                    ack_only: match r.get("serverChannel") {
                        Some(c) => {
                            let g = |k: &str| c.get(k).and_then(Value::as_f64).unwrap_or(0.0);
                            let secs = f("seconds", 60.0).max(1.0);
                            match c.get("ackOnlySent").and_then(Value::as_f64) {
                                Some(n) => n / secs,
                                None => (g("datagramsSent") - g("datagramsAcked") - g("datagramsLost")).max(0.0) / secs,
                            }
                        }
                        None => f("ackonly", 3.15),
                    },
                    view_list: r
                        .get("viewlist")
                        .and_then(Value::as_str)
                        .map(|t| t.split(',').filter_map(|v| v.trim().parse().ok()).filter(|v: &f64| *v > 0.0).collect())
                        .unwrap_or_default(),
                }))
            }
            _ => None,
        }
    }
}

/// The shipped connection's copies: resend i after R_i = clamp(2^min(i,3) (P m + B), R_min, R_max), P the ping
/// (round trip plus the peer's wait before answering), the first one after max(1.15 P, 10) with fast resend.
pub fn shipped_copies(link: &Link, s: &Shipped) -> Copies {
    // The peer answers with an ack after the ack delay, or with its own beat if that leaves first (the two players'
    // beats leave at the same moment of every 100 ms).
    let ack = if s.fast { s.ack_delay.min(s.fast_ack) } else { s.ack_delay };
    let own_beat = (BEAT_MS - link.latency.rem_euclid(BEAT_MS)).rem_euclid(BEAT_MS);
    let ping = link.rtt() + ack.min(if own_beat > 0.0 { own_beat } else { BEAT_MS });
    let base = ping * s.mult + s.bias;
    let r = |i: u32| ((1u32 << i.min(3)) as f64 * base).clamp(s.min_resend, s.max_resend);
    let mut at = vec![0.0];
    let mut t = 0.0;
    // With net_FastRetransmit the peer's ack mask also resends (FastRetransmitFromMask, issue #237): once an ack
    // shows 3 later beats in (beat k + 3 left 300 ms later, is in a one-way trip after, its ack back the ack delay
    // and a one-way trip after that), every ack a round trip or more after the last send sends it again; acks come
    // about every 50 ms (the peer's beats and its acks of ours), so 25 ms on average after that.
    let mask_from = 3.0 * BEAT_MS + link.rtt() + ack;
    for i in 0..12u32 {
        let gap = if i == 0 && s.fast { (s.fast_pings * ping).max(10.0) } else { r(i) };
        let mut next = t + gap;
        if s.fast {
            next = next.min((t + link.rtt().max(5.0)).max(mask_from) + 25.0);
        }
        t = next;
        at.push(t);
    }
    // B2: the duplicate leaves whatever the acks say, before any could come back. The engine sends copies only while
    // the connection has resent something in the last net_DuplicateLossySeconds (10 s): on a lossy link nearly always
    // (a game resends every second or so at 1 % loss), on a clean one never.
    let mut per_ms = 2.0 / BEAT_MS;
    if s.dup_gap > 0.0 && link.loss > 0.0 {
        at.push(s.dup_gap);
        at.sort_by(|a, b| a.total_cmp(b));
        per_ms *= 2.0;
    }
    // A beat and an ack each way per beat (twice with the duplicate).
    Copies { at, per_ms }
}

impl Channel {
    /// Repeats that leave before `t` ms (at g, 3g, 7g, ...).
    pub fn at_before(&self, t: f64) -> usize {
        (0..self.repeats).filter(|&j| self.gap * f64::from((2u32 << j) - 1) < t).count()
    }
}

/// Native ICE's copies: repeats g, 3g, 7g, ... (the gap doubles), the copy loss detection sends once a later datagram
/// is acked and 9/8 of a round trip has passed, then the timeout's, doubling.
pub fn channel_copies(link: &Link, c: &Channel) -> Copies {
    let rtt = link.rtt();
    let ack = 10.0;
    let mut at = vec![0.0];
    let (mut t, mut g) = (0.0, c.gap);
    for _ in 0..c.repeats {
        t += g;
        at.push(t);
        g *= 2.0;
    }
    let next = if c.repeats > 0 { c.gap } else { BEAT_MS };
    let detect = (1.125 * rtt).max(next + rtt + ack);
    // A lost resend is found the same way, by the next beat's datagram being acked (beats leave every 100 ms).
    let again = (1.125 * rtt).max(BEAT_MS + rtt + ack);
    at.push(detect);
    let mut x = detect;
    for _ in 0..8 {
        x += again;
        at.push(x);
    }
    at.sort_by(|a, b| a.partial_cmp(b).unwrap());
    at.dedup_by(|a, b| (*a - *b).abs() < 1.0);
    // Datagrams per beat on the wire: the beat, an ack, and the repeats that leave before the ack is back.
    let repeats_before_ack = (1..=c.repeats as usize).filter(|&i| at.get(i).is_some_and(|&t| t < rtt + ack)).count();
    Copies { at, per_ms: (2.0 + repeats_before_ack as f64) / BEAT_MS }
}

/// Datagrams a player puts on one link a second: its beat's copies, and an ack for each datagram it receives unless
/// one of its own leaves within the ack delay after it (then the ack rides along). Both players' beats leave at the
/// same moment of every 100 ms, so the rule runs over one 100 ms cycle: own sends at h + t_i, receptions at
/// h + L + t_i, for the copies t_i sent while the first is unacked.
pub fn datagrams_per_s(link: &Link, sends: &[f64], hold: f64, ack_ms: f64) -> f64 {
    let own: Vec<f64> = sends.iter().map(|t| (hold + t).rem_euclid(BEAT_MS)).collect();
    let mut acks = 0usize;
    for t in sends {
        let r = (hold + link.latency + t).rem_euclid(BEAT_MS);
        let rides = own.iter().any(|o| (o - r).rem_euclid(BEAT_MS) <= ack_ms);
        if !rides {
            acks += 1;
        }
    }
    10.0 * (sends.len() + acks) as f64
}

// --- Lockstep: pacing, stalls, the order delay ------------------------------------------------------------------

/// The game's pacing (CSimDriver::ThreadRun): beat k leaves at I_k, when beat k - m has run (m = ceil(lag / 100)),
/// I_k = E_(k-m) + 100 m - lag; it arrives d_k after it left and not before beat k - 1 (the stream keeps order),
/// A_k = max(I_k + d_k, A_(k-1)); it runs once it is in and 100 ms after beat k - 1, E_k = max(E_(k-1) + 100, A_k).
/// A late beat stalls the game, and the beats after it leave later by as much, so each starts with the full lag.
/// Returns (total stall ms, pauses of 150 ms or more).
pub fn pace(delays: &[f64], lag: f64) -> (f64, usize) {
    let m = ((lag / BEAT_MS).ceil() as usize).max(1);
    let mut e: Vec<f64> = Vec::with_capacity(delays.len());
    let (mut stall, mut pauses, mut a_prev) = (0.0, 0usize, 0.0f64);
    for (k, &d) in delays.iter().enumerate() {
        let issue = if k < m { k as f64 * BEAT_MS } else { e[k - m] + BEAT_MS * m as f64 - lag };
        let arrival = (issue + d).max(a_prev);
        a_prev = arrival;
        let due = if k > 0 { e[k - 1] + BEAT_MS } else { lag };
        let ek = due.max(arrival);
        stall += ek - due;
        if ek - due >= PAUSE_MS {
            pauses += 1;
        }
        e.push(ek);
    }
    (stall, pauses)
}

/// The issue thread's whole rule (CSimDriver::ThreadRun 0x0073BDF0, SimDriver.cpp): with j the last beat run, beat k
/// is due at E_j + 100 (k - j) - lag, and while j stands still (a stall) the thread keeps issuing as the due times
/// pass, up to `ahead` beats past j (two seconds' worth, 20 at the normal rate). So
///   I_k = the first t with t >= E_j(t) + 100 (k - j(t)) - lag and k - j(t) <= ahead, j(t) the last beat run by t;
/// A_k and E_k as in `pace`. An order given at t goes into the next beat to be issued, k with I_(k-1) < t <= I_k, and
/// is on screen when that beat runs: E_k - t. In a stalled game orders land up to `ahead` beats out, each beat as long
/// as the game's beats are then. `pace` is this rule with the stall's issuing left out (I_k = E_(k-m) + 100 m - lag).
/// Returns (total stall ms, pauses of 150 ms or more, order delays sampled every 25 ms of the run).
pub fn pace_ahead(delays: &[f64], lag: f64, ahead: usize) -> (f64, usize, Vec<f64>) {
    let n = delays.len();
    let m = ((lag / BEAT_MS).ceil() as usize).max(1);
    let mut e: Vec<f64> = Vec::with_capacity(n);
    let mut issue: Vec<f64> = Vec::with_capacity(n);
    let (mut stall, mut pauses, mut a_prev) = (0.0, 0usize, 0.0f64);
    let mut orders = Vec::with_capacity(n * 4);
    let mut grid = 12.5f64;
    for (k, &d) in delays.iter().enumerate() {
        let ik = if k < m {
            k as f64 * BEAT_MS
        } else {
            // The earliest last-run beat j whose window [E_j, E_(j+1)) holds the due time; a later j only moves it on.
            let mut t = f64::NAN;
            for j in k.saturating_sub(ahead)..k {
                let due = (e[j] + BEAT_MS * (k - j) as f64 - lag).max(e[j]);
                if j + 1 >= k || due < e[j + 1] {
                    t = due;
                    break;
                }
            }
            t.max(issue[k - 1])
        };
        issue.push(ik);
        let arrival = (ik + d).max(a_prev);
        a_prev = arrival;
        let due = if k > 0 { e[k - 1] + BEAT_MS } else { lag };
        let ek = due.max(arrival);
        stall += ek - due;
        if ek - due >= PAUSE_MS {
            pauses += 1;
        }
        e.push(ek);
        while grid <= ik {
            orders.push(ek - grid);
            grid += 25.0;
        }
    }
    (stall, pauses, orders)
}

/// The earlier bench report's pacing (report.py `pace` before #529): every beat's delay counted from the moment the
/// bench sent it, S_k = 100 k, and a beat a stalled game sends later no sooner than the quickest delivery after it,
/// A_k = max(S_k + d_k, I_k + d_min). Right for an outage or a large order, which hold the network until a moment
/// whatever is sent; for independent losses it gives every beat after a stall that stall as extra slack, so a run
/// stalls about once, by its slowest delivery less the lag.
pub fn pace_fixed(delays: &[f64], lag: f64) -> (f64, usize) {
    let m = ((lag / BEAT_MS).ceil() as usize).max(1);
    let d_min = delays.iter().cloned().fold(f64::INFINITY, f64::min);
    let mut e: Vec<f64> = Vec::with_capacity(delays.len());
    let (mut stall, mut pauses) = (0.0, 0usize);
    for (k, &d) in delays.iter().enumerate() {
        let issue = if k < m { k as f64 * BEAT_MS } else { e[k - m] + BEAT_MS * m as f64 - lag };
        let arrival = (k as f64 * BEAT_MS + d).max(issue + d_min);
        let due = if k > 0 { e[k - 1] + BEAT_MS } else { lag };
        let ek = due.max(arrival);
        stall += ek - due;
        if ek - due >= PAUSE_MS {
            pauses += 1;
        }
        e.push(ek);
    }
    (stall, pauses)
}

#[derive(Clone, Debug, Default)]
pub struct LockstepPrediction {
    pub hold: f64,
    pub p50: f64,
    pub p99: f64,
    /// (lag, stall ms/min, pauses per 10 min): the first-order formula 600 E[(Dmax - lag)+], 6000 P(Dmax > lag + 150).
    pub by_lag: Vec<(f64, f64, f64)>,
    /// The same through the pacing recursion on delays drawn from the model.
    pub by_lag_paced: Vec<(f64, f64, f64)>,
    /// `pace_ahead`: (lag, stall ms/min, pauses per 10 min) and (lag, order on screen p50, p99 in ms).
    pub by_lag_ahead: Vec<(f64, f64, f64)>,
    pub order_by_lag: Vec<(f64, f64, f64)>,
    pub lag_needed: Option<f64>,
    pub lag_needed_paced: Option<f64>,
    pub copies: f64,
    pub datagrams_per_s: f64,
    pub stall_event_ms: Option<f64>,
    pub delivery_q: Vec<f64>,
    /// Frozen a minute by connections libjuice drops (a part of every by_lag figure).
    pub consent_ms: f64,
    /// Share of beats on one wire in the delay bands [80, 200), [200, 420), [420, 900), 900+: simulated, and from F_A.
    pub wire_bands: Vec<f64>,
    pub dist_bands: Vec<f64>,
    /// The delivery a beat sees in the stream, after waiting for the beats before it: F_A(x) = prod_j F_D(x + 100 j).
    pub stream_p99: f64,
}

pub fn lag_needed(by_lag: &[(f64, f64, f64)]) -> Option<f64> {
    by_lag.iter().find(|(_, s, p)| *s <= 60.0 && *p <= 1.0).map(|(l, _, _)| *l)
}

pub fn lockstep(link: &Link, setup: &Setup, players: u32, calib: &Calib, event: Option<&Event>) -> LockstepPrediction {
    let (copies, hold, ack) = match setup {
        Setup::Shipped(s) => {
            let ack = if s.fast { s.ack_delay.min(s.fast_ack) } else { s.ack_delay };
            (shipped_copies(link, s), if s.flush { 0.0 } else { s.send_delay } + calib.eps_plain, ack)
        }
        Setup::Channel(c, _) => (channel_copies(link, c), calib.eps_channel, 10.0),
        Setup::Server(_) => unreachable!(),
    };
    let d = delivery(link, &copies, hold);
    let stream = d.hol(BEAT_MS);
    let links = players * (players - 1);
    let dmax = d.max_iid(links);
    let consent = if link.consent { consent_drop_ms_per_min(link, players) } else { 0.0 }
        + if link.echo { echo_drop_ms_per_min(link, players) } else { 0.0 };
    let mut out = LockstepPrediction {
        hold,
        p50: d.quantile(0.5),
        p99: d.quantile(0.99),
        delivery_q: qs().iter().map(|&q| stream.quantile(q)).collect(),
        stream_p99: stream.quantile(0.99),
        ..Default::default()
    };
    out.consent_ms = consent;
    for lag in lags() {
        out.by_lag.push((lag, 600.0 * dmax.excess(lag) + consent, 6000.0 * dmax.tail(lag + PAUSE_MS)));
    }
    // The same model beat by beat: every wire's datagrams in time order on one loss chain, so a run of losses that
    // spans two beats delays both, then the game's pacing over the slowest wire of each beat.
    let beats = 60_000usize;
    let repeats_always = match setup {
        Setup::Channel(..) => link.rtt() + ack,
        _ => 0.0,
    };
    // A sender's datagrams to its `share` peers go through one loss chain (its home connection in the lab).
    let per_sender = (link.share.round() as usize).clamp(1, links as usize);
    // Where losses come in runs, each player's home line (upload and download) is one loss timeline that every link
    // through it shares (LineLoss), stepped at the datagrams the line carries: NATIVE_LINK_DATAGRAMS_PER_S for each
    // of the sender's links.
    let shared_lines = |base: u64| -> Option<Vec<(LineLoss, LineLoss)>> {
        if link.burst <= 1.0 || link.homes.len() < 2 || link.share < 1.5 || std::env::var_os("NETMODEL_LINE_CHAINS_OFF").is_some() {
            return None;
        }
        if !matches!(setup, Setup::Channel(..)) {
            return None;
        }
        let ph = 1.0 - (1.0 - link.loss).max(0.0).sqrt();
        let slot = 1000.0 / (NATIVE_LINK_DATAGRAMS_PER_S * link.share);
        let ms = beats as f64 * BEAT_MS + 10_000.0;
        Some((0..players as u64).map(|i| (LineLoss::new(ph, link.burst, slot, ms, base ^ 0x11E0_0000 ^ (2 * i)), LineLoss::new(ph, link.burst, slot, ms, base ^ 0x11E0_0000 ^ (2 * i + 1)))).collect())
    };
    let make_wires = |base: u64| -> Vec<Vec<f64>> { let lines_by_player = shared_lines(base); match setup {
        // Native ICE runs on NetChannel: its repeats, loss rules and doubling timeout, as the client-server views.
        Setup::Channel(c, sh) => (0..links as usize)
            .map(|w| {
                let routine = 1 + c.at_before(link.rtt() + ack);
                let per_link = 10.0 * (routine as f64 + 1.0); // a beat, its repeats before the ack, an ack a beat
                let sv = Server {
                    view: 60.0,
                    spread: 0.0,
                    cc: false,
                    ack_delay: ack,
                    min_rto: 50.0,
                    interp: false,
                    adaptive: false,
                    floor: 0,
                    max: 0,
                    synth: 0,
                    apm: 0.0,
                    // This link's beats and acks; the sender's other links on the same loss chain are foreign_rate.
                    down_rate: Some(10.0 + 10.0),
                    repeats: c.repeats,
                    repeat_gap: c.gap,
                    read_block: 0.0,
                    reorder_persist: link.reorder_persist,
                    gc_ms: 0.0, // lockstep: the orders leave from the game's thread, not the sim's
                    gc_next_ms: 0.0,
                    gc_spread: 0.0,
                    gc_list: Vec::new(),
                    view_list: Vec::new(),
                    timeout_copy: 0.0,
                    beat: 0.0, // the beats are the stream's own; no separate message
                    ack_only: 0.0,
                    // NETMODEL_STREAM_ACKS=n (diagnostic): n acknowledgement messages a beat instead of one per other player.
                    stream_hold: sh.send_delay,
                    foreign_rate: (link.share - 1.0).max(0.0) * per_link,
                    // Wire w = A (n - 1) + j: A's datagrams to its j-th peer B (the numbering of the beat round).
                    lines: lines_by_player.as_ref().map(|l| {
                        let n = players as usize;
                        let (a, j) = (w / (n - 1), w % (n - 1));
                        let b = if j >= a { j + 1 } else { j };
                        [l[a].0.clone(), l[b].1.clone(), l[b].0.clone(), l[a].1.clone()]
                    }),
                    stream_acks: if link.stream_acks {
                        std::env::var("NETMODEL_STREAM_ACKS").ok().and_then(|v| v.parse().ok()).unwrap_or(players.saturating_sub(1))
                    } else {
                        0
                    },
                };
                let cal = Calib { eps_server: hold, ..calib.clone() };
                // NETMODEL_SAME_CHAIN=1 (diagnostic): every link draws the same losses, as if one burst hit them all.
                let seed = if std::env::var_os("NETMODEL_SAME_CHAIN").is_some() { base } else { base + w as u64 };
                simulate_views(link, &sv, &cal, beats, seed)
                    .iter()
                    .enumerate()
                    .map(|(k, a)| a - k as f64 * BEAT_MS)
                    .collect()
            })
            .collect(),
        _ => (0..(links as usize).div_ceil(per_sender))
            .flat_map(|w| simulate_wire(link, &copies, hold, repeats_always, beats, base + w as u64, per_sender))
            .collect(),
    } };
    let wires = make_wires(0x5eed);
    out.wire_bands = bands(&wires[0], &[80.0, 200.0, 420.0, 900.0]);
    out.dist_bands = [80.0, 200.0, 420.0, 900.0].windows(2).map(|w| stream.tail(w[0]) - stream.tail(w[1])).chain([stream.tail(900.0)]).collect();
    // One delay series per player whose freezes are counted: without the ack round every player waits for the slowest
    // wire of the beat; with it each player C waits for its own acknowledgements (CClientBase::IsReadyForBeat reads
    // mLatestAckReceived, the acks C itself received), and the frozen time is the players' mean, as the lab counts it.
    let observers: Vec<Vec<f64>> = if link.ack_round && players >= 2 {
        // Wire w = A (n - 1) + j carries A's beats to its j-th peer B. Each B's ack of a beat goes to the n - 1 others
        // on its own links, drawn the same way with other seeds. For player C:
        //   ready_C(k) = max( max_A w_AC(k), max_{B != C} [ max_A w_AB(k) + ack_BC(k) ] ).
        let n = players as usize;
        let ack_wires = make_wires(0xacc0);
        let peer = |a: usize, j: usize| if j >= a { j + 1 } else { j };
        let slot = |a: usize, b: usize| a * (n - 1) + (0..n - 1).find(|&j| peer(a, j) == b).unwrap();
        (0..n)
            .map(|c| {
                (0..beats)
                    .map(|k| {
                        let beat_in = |b: usize| (0..n).filter(|&a| a != b).map(|a| wires[slot(a, b)][k]).fold(0.0, f64::max);
                        let mut ready = beat_in(c);
                        for b in (0..n).filter(|&b| b != c) {
                            ready = ready.max(beat_in(b) + ack_wires[slot(b, c)][k]);
                        }
                        ready
                    })
                    .collect()
            })
            .collect()
    } else {
        vec![(0..beats).map(|k| wires.iter().map(|w| w[k]).fold(0.0, f64::max)).collect()]
    };
    // NETMODEL_READY_TAIL=1 (diagnostic): the share of players' beats whose slowest path (beat and acknowledgements)
    // passes 400, 450 and 500 ms, and the mean wait past 500 of those, to set against the lab's beat logs.
    if std::env::var_os("NETMODEL_READY_TAIL").is_some() {
        let all: Vec<f64> = observers.iter().flatten().copied().collect();
        let n = all.len().max(1) as f64;
        let share = |x: f64| 100.0 * all.iter().filter(|&&d| d > x).count() as f64 / n;
        let over: Vec<f64> = all.iter().filter(|&&d| d > 500.0).map(|d| d - 500.0).collect();
        eprintln!("ready tail: >400 {:.3}% >450 {:.3}% >500 {:.3}%, mean past 500 {:.0} ms", share(400.0), share(450.0), share(500.0),
            over.iter().sum::<f64>() / over.len().max(1) as f64);
    }
    let minutes = beats as f64 * BEAT_MS / 60_000.0;
    for lag in lags() {
        let (mut s, mut p) = (0.0, 0.0);
        for d in &observers {
            let (si, pi) = pace(d, lag);
            s += si;
            p += pi as f64;
        }
        let m = observers.len() as f64;
        out.by_lag_paced.push((lag, s / m / minutes + consent, p / m * 10.0 / minutes));
        let (mut s, mut p, mut orders) = (0.0, 0.0, Vec::new());
        for d in &observers {
            let (si, pi, oi) = pace_ahead(d, lag, AHEAD_BEATS);
            s += si;
            p += pi as f64;
            orders.extend(oi);
        }
        out.by_lag_ahead.push((lag, s / m / minutes + consent, p / m * 10.0 / minutes));
        orders.sort_by(|a, b| a.partial_cmp(b).unwrap());
        let at = |q: f64| orders.get(((orders.len() as f64 - 1.0) * q).round() as usize).copied().unwrap_or(f64::NAN);
        out.order_by_lag.push((lag, at(0.5), at(0.99)));
    }
    out.lag_needed = lag_needed(&out.by_lag);
    out.lag_needed_paced = lag_needed(&out.by_lag_paced);
    out.copies = copies_sent(link, &copies, ack);
    // The copies that leave before the first one's ack is back (the repeats of native ICE; one for the others).
    // B2's duplicate on the shipped path is routine too.
    let dup = match setup {
        Setup::Shipped(s) if s.dup_gap > 0.0 => s.dup_gap,
        _ => -1.0,
    };
    let routine: Vec<f64> = copies.at.iter().cloned().filter(|&t| t == 0.0 || t == dup || (matches!(setup, Setup::Channel(..)) && t < link.rtt() + ack)).collect();
    out.datagrams_per_s = datagrams_per_s(link, &routine, hold, ack) + 10.0 * (out.copies - routine.len() as f64).max(0.0);
    if let Some(ev) = event {
        out.stall_event_ms = Some(lockstep_event(link, setup, &copies, hold, ev, 500.0));
    }
    out
}

/// libjuice's consent checks (RFC 7675): every 4 to 6 s each end of each link asks the other, and drops the connection
/// after 30 s without an answer, so after 6 checks in a row fail. A check fails when the request or the answer is
/// lost, f = 1 - (1 - p)^2. Each end starts a run of 6 failures (1 - f) f^6 times per check, 12 checks a minute; a
/// dropped link freezes everyone until it is up again: 21 drops in three lab games at 16 % loss on every home
/// connection were down 5.5 s and froze the game 6.2 s each (drop_cost.py over the link logs; the lab with fixed
/// neighbour entries; the 12.5 s measured before included the lab's ARP holds):
///   frozen per minute = n (n - 1) 12 (1 - f) f^6 6,200 ms.
/// Those three games froze 9.8 s a minute; this term says 7.1.
/// With consent_from_requests (net_NativeNetConsent 1) the peer's own check, one per 4 to 6 s too, renews consent
/// when it arrives (it crosses once, lost with p), so a period counts as failed only when both fail: f becomes f p.
/// Seven 12 % lab games without it: 10 failures, all "Consent expired", 1.43 a game against this term's 1.3. Five
/// more without it: 8 drops (0.46 a minute, the term 0.35); with it, none in five games.
pub const CONSENT_RECONNECT_MS: f64 = 6200.0;
pub fn consent_drop_ms_per_min(link: &Link, players: u32) -> f64 {
    let mut f = 1.0 - (1.0 - link.loss).powi(2);
    if link.consent_requests {
        f *= link.loss;
    }
    let checkers = (players * (players - 1)) as f64;
    checkers * 12.0 * (1.0 - f) * f.powi(6) * CONSENT_RECONNECT_MS
}

/// Our netlink's echo watchdog (Link.cpp): the offerer of each link sends an echo every second and drops the link when
/// no answer came for 10 s. An answer arrives a second after the one before it, so the link drops when 9 echo round
/// trips in a row fail, f = 1 - (1 - p)^2 each: (1 - f) f^9 runs a second, on n (n - 1) / 2 links. A drop costs less
/// than a consent drop (the link is offered again at once): three lab games at 16 % loss on every home connection,
/// consent on, alive_data off, had 3 "no echo answer" drops in 9 minutes (0.33 a minute against this term's 0.36),
/// and the two the link logs show froze the game 0.8 and 2.0 s, 1.4 on average (drop_cost.py; fixed neighbour
/// entries). With alive_data (net_NativeNetAlive 1) the game's own datagrams, about 20 a second, answer too: no drop
/// in three games.
pub const ECHO_RECONNECT_MS: f64 = 1400.0;
pub fn echo_drop_ms_per_min(link: &Link, players: u32) -> f64 {
    if link.alive_data {
        return 0.0;
    }
    let f = 1.0 - (1.0 - link.loss).powi(2);
    let links = (players * (players - 1) / 2) as f64;
    links * 60.0 * (1.0 - f) * f.powi(9) * ECHO_RECONNECT_MS
}

/// Share of values in [e0, e1), [e1, e2), ..., [e_last, inf).
pub fn bands(xs: &[f64], edges: &[f64]) -> Vec<f64> {
    let n = xs.len().max(1) as f64;
    (0..edges.len())
        .map(|i| {
            let hi = edges.get(i + 1).copied().unwrap_or(f64::INFINITY);
            xs.iter().filter(|&&x| x >= edges[i] && x < hi).count() as f64 / n
        })
        .collect()
}

/// One wire beat by beat, the model's own assumptions drawn in time order: beat k leaves at 100 k + h, its copy j at
/// 100 k + h + t_j while the copies before it are lost (and, for native ICE, every copy before `always` ms, the
/// repeats that leave before the ack is back); the wire's other datagrams (acks, keepalives) fill each beat evenly
/// up to `per_ms`. Each datagram moves the Gilbert-Elliott chain one step and is lost in its bad state; one that gets
/// through takes delta, and no sooner than the one before it on an ordered wire. Returns each beat's delay.
pub fn simulate_wire(link: &Link, c: &Copies, hold: f64, always: f64, beats: usize, seed: u64, wires: usize) -> Vec<Vec<f64>> {
    use std::cmp::Ordering;
    use std::collections::BinaryHeap;
    #[derive(PartialEq)]
    struct Ev(f64, usize, usize, usize); // time, beat (usize::MAX: filler), copy, wire
    impl Eq for Ev {}
    impl PartialOrd for Ev {
        fn partial_cmp(&self, o: &Self) -> Option<Ordering> {
            Some(self.cmp(o))
        }
    }
    impl Ord for Ev {
        fn cmp(&self, o: &Self) -> Ordering {
            o.0.partial_cmp(&self.0).unwrap_or(Ordering::Equal)
        }
    }
    let mut rng = Rng::new(seed);
    let ow = link.one_way_dist().cdf();
    let p = link.loss.clamp(0.0, 0.999);
    let (to_good, to_bad) = if link.burst <= 1.0 { (1.0, p) } else { (1.0 / link.burst, p / link.burst / (1.0 - p)) };
    let mut bad = rng.unit() < p;
    let mut lost = |rng: &mut Rng| -> bool {
        if link.burst <= 1.0 {
            rng.unit() < p
        } else {
            bad = if bad { rng.unit() >= to_good } else { rng.unit() < to_bad };
            bad
        }
    };
    let fillers = ((c.per_ms * link.share * BEAT_MS).round() as usize).saturating_sub(wires);
    let mut q = BinaryHeap::new();
    for k in 0..beats {
        let s = k as f64 * BEAT_MS + hold;
        for w in 0..wires {
            q.push(Ev(s, k, 0, w));
            for (j, &t) in c.at.iter().enumerate().skip(1) {
                if t < always {
                    q.push(Ev(s + t, k, j, w));
                }
            }
        }
        for i in 0..fillers {
            q.push(Ev(k as f64 * BEAT_MS + (i + 1) as f64 * BEAT_MS / (fillers + 1) as f64, usize::MAX, 0, 0));
        }
    }
    let mut first = vec![vec![f64::INFINITY; beats]; wires];
    let mut last_arrival = vec![0.0f64; wires];
    while let Some(Ev(t, k, j, w)) = q.pop() {
        let is_lost = lost(&mut rng);
        if k == usize::MAX {
            continue;
        }
        if is_lost {
            // The next copy leaves only while this message is still not in (repeats before `always` are queued).
            if first[w][k].is_infinite() {
                if let Some(&next) = c.at.get(j + 1) {
                    if next >= always {
                        q.push(Ev(k as f64 * BEAT_MS + hold + next, k, j + 1, w));
                    }
                }
            }
            continue;
        }
        let mut arr = t + sample(&ow, &mut rng);
        if !link.reorder {
            arr = arr.max(last_arrival[w]);
            last_arrival[w] = arr;
        }
        if arr < first[w][k] {
            first[w][k] = arr;
        }
    }
    // In order: a beat is handed on once the ones before it are.
    first
        .iter()
        .map(|fw| {
            let mut prev = 0.0f64;
            fw.iter()
                .enumerate()
                .map(|(k, f)| {
                    let a = if f.is_finite() { f.max(prev) } else { prev + crate::dist::MISSING_MS };
                    prev = a;
                    a - k as f64 * BEAT_MS
                })
                .collect()
        })
        .collect()
}

/// A one-off event in a run: no connection for `outage_ms`, or a large order of `burst_bytes`.
#[derive(Clone, Debug)]
pub struct Event {
    pub outage_ms: f64,
    pub burst_bytes: f64,
}

impl Event {
    pub fn from_run(r: &Value, link: &Link) -> Option<Event> {
        let burst = r.get("burstbytes").and_then(Value::as_f64).unwrap_or(0.0);
        let outage = link.partitions.iter().map(|(_, l)| l * 1000.0).sum::<f64>();
        if burst > 0.0 || outage > 0.0 {
            Some(Event { outage_ms: outage, burst_bytes: burst })
        } else {
            None
        }
    }
}

/// The first copy at or after x on a schedule.
fn first_copy_after(at: &[f64], x: f64) -> f64 {
    at.iter().cloned().find(|&t| t >= x).unwrap_or(f64::INFINITY)
}

/// The stall an event causes at order delay `lag`, in ms:
/// - an outage of T: the game stands still until the latest beat sent before it ends arrives,
///   max over s in [0, min(T, lag)] of c(T - s) + h + L - lag, c(x) the first copy at or after x (native ICE also
///   resends everything when the peer's first datagram after the silence arrives, about 50 ms + L after the end);
/// - a large order of X bytes: the beats behind it wait (X - backlog) / rate, or X / (B/8 eff) on a slow uplink:
///   stall = wait + h + L - lag.
pub fn lockstep_event(link: &Link, setup: &Setup, copies: &Copies, hold: f64, ev: &Event, lag: f64) -> f64 {
    let mut worst: f64 = 0.0;
    if ev.outage_ms > 0.0 {
        let t = ev.outage_ms;
        let mut s = 0.0;
        while s <= t.min(lag) {
            let mut c = first_copy_after(&copies.at, t - s);
            if let Setup::Channel(..) = setup {
                c = c.min(t - s + 50.0 + link.latency);
            }
            worst = worst.max(c + hold + link.latency - lag);
            s += BEAT_MS;
        }
    }
    if ev.burst_bytes > 0.0 {
        let (rate, backlog, eff) = match setup {
            Setup::Shipped(s) | Setup::Channel(_, s) => (s.rate, s.backlog, if matches!(setup, Setup::Channel(..)) { 1168.0 / 1260.0 } else { 497.0 / 540.0 }),
            Setup::Server(_) => unreachable!(),
        };
        let mut wait = ((ev.burst_bytes - backlog).max(0.0) / rate) * 1000.0;
        if link.bandwidth_kbps > 0.0 {
            let by_line = ev.burst_bytes * 8.0 / (link.bandwidth_kbps * eff);
            wait = wait.max(by_line);
        }
        worst = worst.max(wait + hold + link.latency - lag);
    }
    worst.max(0.0)
}

// --- Client-server -------------------------------------------------------------------------------------------

#[derive(Clone, Debug, Default)]
pub struct ServerPrediction {
    pub view_p50: f64,
    pub view_p99: f64,
    /// The display's mean depth in beats, and P(depth = k) for k = 0..=10.
    pub depth: f64,
    pub depth_p: Vec<f64>,
    pub lateness_q50: f64,
    pub lateness_q95: f64,
    pub order_p50: f64,
    pub order_p99: f64,
    pub stall_real_per_min: f64,
    pub stall_per_min: f64,
    pub down_kbs: f64,
    pub up_kbs: f64,
    pub event_stall_ms: Option<f64>,
    pub event_order_wait_ms: Option<f64>,
    /// After an outage the display is T behind and catches up at most 15 % faster than real time (wld_SkewRateAdjustMax
    /// 1.15): T / 0.15 seconds with orders late by max(0, T - 0.15 t) at t seconds after it.
    pub event_catchup_s: Option<f64>,
    pub order_q: Vec<f64>,
    /// The model beat by beat (simulate_views) through the client's own display code (`scfa_netbench carrier=display`,
    /// when `--display <scfa_netbench>` is given): frozen ms a minute as the display counts it, the same less the
    /// made-up beats' cover from the moments real beats were shown (as the lab measures it), the mean depth.
    pub sim: Option<(f64, f64, f64, f64)>,
}

/// The channel's time threshold for loss detection in eighths of a round trip: 9 at the start, raised by one for
/// each loss it counted too early, up to 16 (NetChannel.cpp kMaxReorderTimeEighths), never lowered.
pub static REORDER_EIGHTHS: std::sync::OnceLock<f64> = std::sync::OnceLock::new();

/// `--loss-rules simple`: the server resends a lost datagram once an ack shows a later one in and 9/8 RTT have
/// passed since it left, with no count rule, no timeout and nothing raised (the formulas' assumption).
pub static SIMPLE_LOSS_RULES: std::sync::OnceLock<bool> = std::sync::OnceLock::new();

/// The display bench, when given (`--display <scfa_netbench>`).
pub static DISPLAY_BENCH: std::sync::OnceLock<String> = std::sync::OnceLock::new();

thread_local! {
    // Diagnostic counts of the last simulate_views: datagrams counted lost by distance, by time, by the timeout; sent.
    pub static LOSS_COUNTS: std::cell::RefCell<[usize; 10]> = const { std::cell::RefCell::new([0; 10]) };
    // The wire's resend timeout and time rule (ms) summed over its round-trip samples, and their count: what the
    // channel's timers stood at on average, for the order's way up (order_up).
    pub static WIRE_TIMERS: std::cell::Cell<(f64, f64, u64)> = const { std::cell::Cell::new((0.0, 0.0, 0)) };
}

/// The server's views beat by beat, the model's own assumptions drawn in time order: tick k's view leaves at 100 k
/// as n datagrams (n from the log-normal view size), the link's other datagrams evenly between; each moves the
/// download's Gilbert-Elliott chain one step and is lost in its bad state, and one that gets through takes eps + delta
/// (in order on an ordered link). The client acks within the ack delay of a datagram coming in, one ack for all that
/// came meanwhile, on the upload's own loss chain. The server finds losses by NetChannel's rules (NetChannel.cpp
/// DetectLoss): a datagram is lost once one sent `thr` later is acked (thr starts at 3), or once one after it is acked
/// and it is e/8 of a round trip old (e starts at 9), or when it is older than the timeout; a datagram counted lost
/// whose ack comes after all raises thr to its distance + 1 (up to 64) or e by one (up to 16), and neither comes down.
/// A lost datagram goes again at once. A view is in when all its datagrams are, and handed on in order. Returns each
/// view's arrival in ms.
/// ChannelConfig::reorderPersist in the simulation: one more datagram counted lost; enough of them with none spurious
/// put the reordering allowance back to its start. `PERSIST` is read from the thread's server settings.
fn note_lost_with(persist: u32, start_eighths: f64, since: &mut u32, eighths: &mut f64, thr: &mut usize) {
    if persist == 0 {
        return;
    }
    *since += 1;
    if *since >= persist {
        *since = 0;
        if *thr != 3 || *eighths != start_eighths {
            LOSS_COUNTS.with(|c| c.borrow_mut()[6] += 1);
        }
        *eighths = start_eighths;
        *thr = 3;
    }
}

pub fn simulate_views(link: &Link, s: &Server, calib: &Calib, beats: usize, seed: u64) -> Vec<f64> {
    use std::cmp::Ordering;
    use std::collections::{BTreeMap, BTreeSet, BinaryHeap, VecDeque};
    #[derive(Clone, Copy, PartialEq)]
    enum Kind {
        Down(usize), // a datagram leaving the server, of payload id (usize::MAX: the link's other datagrams)
        AckSend,
        AckIn(f64, usize), // the client's ack: when it left, the newest sequence in by then
        Check(usize),      // the time rule for one sequence
        Timeout(usize),
        Repeat(usize, u32), // reliable repeat j of payload id
        Foreign,            // another channel's datagram on the same download loss chain (Server::foreign_rate)
    }
    #[derive(PartialEq)]
    struct Ev(f64, Kind);
    impl Eq for Ev {}
    impl PartialOrd for Ev {
        fn partial_cmp(&self, o: &Self) -> Option<Ordering> {
            Some(self.cmp(o))
        }
    }
    impl Ord for Ev {
        fn cmp(&self, o: &Self) -> Ordering {
            o.0.partial_cmp(&self.0).unwrap_or(Ordering::Equal)
        }
    }
    struct Chain {
        bad: bool,
        p: f64,
        to_good: f64,
        to_bad: f64,
        iid: bool,
    }
    impl Chain {
        fn step(&mut self, rng: &mut Rng) -> bool {
            self.bad = if self.iid { rng.unit() < self.p } else if self.bad { rng.unit() >= self.to_good } else { rng.unit() < self.to_bad };
            self.bad
        }
    }
    struct Dg {
        sent: f64,
        pid: usize,
        arrive: f64, // INFINITY: lost
    }
    LOSS_COUNTS.with(|c| *c.borrow_mut() = [0; 10]);
    let mut rng = Rng::new(seed);
    let ow_dist = link.one_way_dist();
    let ow = ow_dist.cdf();
    let p = link.loss.clamp(0.0, 0.999);
    let chain = |rng: &mut Rng| Chain {
        bad: rng.unit() < p,
        p,
        to_good: 1.0 / link.burst.max(1.0),
        to_bad: p / link.burst.max(1.0) / (1.0 - p),
        iid: link.burst <= 1.0,
    };
    let mut down_chain = chain(&mut rng);
    let mut up_chain = chain(&mut rng);
    let rtt = link.rtt();
    // RFC 6298 as Rto() has it: srtt + max(4 rttvar, 1 ms) + the most the peer delays an ack, at least 50 ms.
    // rttvar settles at the mean distance of a round trip (two one-way delays) from its mean.
    let rttvar = {
        let mut r2 = Rng::new(seed ^ 0x77);
        let xs: Vec<f64> = (0..20_000).map(|_| sample(&ow, &mut r2) + sample(&ow, &mut r2)).collect();
        let m = xs.iter().sum::<f64>() / xs.len() as f64;
        xs.iter().map(|x| (x - m).abs()).sum::<f64>() / xs.len() as f64
    };
    let _ = &ow_dist;
    let mut rto = (rtt + (4.0 * rttvar).max(1.0) + 25.0).max(s.min_rto); // ChannelConfig::minRtoUs (--minrto)
    // The channel's own estimate (NetChannel::SampleRtt, RFC 6298): each ack that names a new newest datagram samples
    // its round trip less the receiver's hold (up to 25 ms); the resend timeout and the time rule follow it. On a
    // reordering link the newest acked datagram is mostly a quick one, so the estimate sits low (the worst network:
    // 225 ms in the model, 195-210 in the lab server's counters, against 250 from the link's delay).
    // NETMODEL_FIXED_RTT=1 (diagnostic): the round trip and its spread from the link's delays, as before 2026-12-08.
    let live_rtt = std::env::var_os("NETMODEL_FIXED_RTT").is_none();
    let rtt_from_lost = std::env::var_os("NETMODEL_RTT_LOST").is_some();
    let timeout_as_time = std::env::var_os("NETMODEL_TIMEOUT_AS_TIME").is_some();
    let (mut srtt, mut svar, mut latest_rtt, mut samples) = (rtt, rttvar, rtt, 0u64);
    let time_rule_rtt = |srtt: f64, latest: f64| if live_rtt { srtt.max(latest) } else { rtt };
    let start_eighths = REORDER_EIGHTHS.get().copied().unwrap_or(9.0);
    let mut eighths = start_eighths;
    let mut thr = 3usize;
    // NETMODEL_START_ALLOW=datagrams:eighths (diagnostic): the reordering allowance a link starts with, as the lab
    // server's links on the worst network reached in their first seconds.
    if let Some((t, e)) = std::env::var("NETMODEL_START_ALLOW").ok().and_then(|v| {
        let (t, e) = v.split_once(':')?;
        Some((t.parse::<usize>().ok()?, e.parse::<f64>().ok()?))
    }) {
        thr = t;
        eighths = e;
    }
    let mut lost_since_spurious = 0u32; // reorder_persist
    // The client reads its socket except for `read_block` ms after each view, which lands about a one-way delay after
    // its beat: what arrives in the block is seen at its end.
    let block_phase = rtt / 2.0 + calib.eps_server;
    let seen = |a: f64| -> f64 {
        if s.read_block <= 0.0 {
            return a;
        }
        let start = ((a - block_phase) / BEAT_MS).floor() * BEAT_MS + block_phase;
        if a < start + s.read_block { start + s.read_block } else { a }
    };
    // The timeout doubles each time it fires (up to 6 times) and starts over when an ack takes anything off.
    let mut backoff = 0u32;
    let sigma = s.spread.max(0.0);
    let mu = s.view.max(1.0).ln() - sigma * sigma / 2.0;
    let mut q = BinaryHeap::new();
    let mut left = vec![0usize; beats];
    let mut pid_view: Vec<usize> = Vec::new();
    let mut views = 0.0;
    let mut gc_scale = 1.0;
    let mut ack_times: Vec<f64> = Vec::new();
    let mut tick_at: Vec<f64> = Vec::with_capacity(beats); // each tick's view leaving (its beat plus any collection)
    const BEATS_PER_MINUTE: usize = (60_000.0 / BEAT_MS) as usize;
    for k in 0..beats {
        let z = inverse_normal(rng.unit().clamp(1e-9, 1.0 - 1e-9));
        let mu = if s.view_list.is_empty() {
            mu
        } else {
            s.view_list[(k / BEATS_PER_MINUTE) % s.view_list.len()].max(1.0).ln() - sigma * sigma / 2.0
        };
        let n = ((mu + sigma * z).exp() / SERVER_PAYLOAD).ceil().max(1.0) as usize;
        left[k] += n; // += : acknowledgements sent before it may already have joined this beat
        views += n as f64;
        // One draw per collection (only with a spread), shared by its beat and the next.
        if k % GC_EVERY_BEATS == 0 && k > 0 && s.gc_ms > 0.0 {
            gc_scale = if s.gc_spread > 0.0 {
                (s.gc_spread * inverse_normal(rng.unit().clamp(1e-9, 1.0 - 1e-9))).exp()
            } else {
                1.0
            };
        }
        let late = if !s.gc_list.is_empty() {
            // Beat k is j beats after collection n (the first at beat 70).
            let j = k % GC_EVERY_BEATS;
            let n = k / GC_EVERY_BEATS;
            if n >= 1 {
                s.gc_list[(n - 1) % s.gc_list.len()].get(j).copied().unwrap_or(0.0)
            } else {
                0.0
            }
        } else {
            match k % GC_EVERY_BEATS {
                0 if k > 0 => s.gc_ms * gc_scale,
                1 if k > 1 => s.gc_next_ms * gc_scale,
                _ => 0.0,
            }
        };
        tick_at.push(k as f64 * BEAT_MS + late);
        for _ in 0..n {
            q.push(Ev(k as f64 * BEAT_MS + late, Kind::Down(pid_view.len())));
            pid_view.push(k);
        }
        // Acknowledgements of the others' beat k, each sent when that beat reaches this sender: a one-way delay after
        // 100 k, later by the repeat schedule for each copy lost (g, 3 g, 7 g, ...). Each joins the first beat this
        // link sends after it, which is handed on only once it is in.
        for _ in 0..s.stream_acks {
            let mut lost = 0u32;
            while lost < s.repeats && rng.unit() < p {
                lost += 1;
            }
            let wait = if lost == 0 { 0.0 } else { s.repeat_gap * (f64::from(1u32 << lost) - 1.0) };
            ack_times.push(k as f64 * BEAT_MS + calib.eps_server + sample(&ow, &mut rng) + wait);
        }
    }
    // The acknowledgements as they leave: the first one waiting starts the send delay; a beat before it is up takes
    // all that wait into its own datagram; otherwise they leave together when it is up, ahead of the next beat.
    ack_times.sort_by(|a, b| a.partial_cmp(b).unwrap());
    let mut i = 0;
    while i < ack_times.len() {
        let first = ack_times[i];
        let due = first + s.stream_hold;
        let beat = (first / BEAT_MS).ceil() * BEAT_MS;
        let leave = if beat <= due { beat } else { due };
        while i < ack_times.len() && ack_times[i] <= leave {
            i += 1;
        }
        if beat <= due {
            continue; // in the beat's datagram
        }
        let v = (leave / BEAT_MS).ceil() as usize;
        if v < beats {
            q.push(Ev(leave, Kind::Down(pid_view.len())));
            pid_view.push(v);
            left[v] += 1;
            views += 1.0;
        }
    }
    let total_s = beats as f64 * BEAT_MS / 1000.0;
    let extra = match s.down_rate {
        Some(r) => (r - views / total_s).max(0.0),
        None => calib.server_extra_down,
    };
    // NETMODEL_EXTRA_RELIABLE=1 (diagnostic): the link's other datagrams are reliable data in the views' own ordered
    // stream (the server's Lua sync and tables share the reliable stream with the views), so each joins the next view
    // and a lost one holds the views behind it; otherwise they only move the loss chain.
    let extra_reliable = std::env::var_os("NETMODEL_EXTRA_RELIABLE").is_some();
    // The server's beat message (ServerNet's ESeatMessage::Beat) goes in a datagram of its own nearly every tick, with
    // the tick: unreliable only, no reliable data, acknowledged by the player. Lab link lines (`--link-stats`) of two
    // 5-minute games: 2,892-2,917 of 8,715-8,962 datagrams a player, out of about 3,000 ticks (C-131). Its ack shows
    // the server a view lost at the tick's end sooner: on the bench's real channel it cut frozen time 83 -> 9 ms a
    // minute on the lab's lossy link (C-133). With the beat, the rest of the link's other datagrams are the server's
    // ack-only ones (`ack_only` a second, spread over the run), which the player doesn't acknowledge; without it (the
    // lockstep links, bench rows before the beat) they spread over the run from the measured rate as before.
    // `beat` is the share of ticks that send it; NETMODEL_EXTRA_BEAT=<share> overrides it on a link that has it.
    let extra_beat: f64 = if s.beat > 0.0 {
        std::env::var("NETMODEL_EXTRA_BEAT").ok().and_then(|v| v.parse().ok()).unwrap_or(s.beat)
    } else {
        0.0
    };
    let extra = if extra_beat > 0.0 {
        for &at in &tick_at {
            if rng.unit() < extra_beat {
                q.push(Ev(at, Kind::Down(usize::MAX)));
            }
        }
        // NETMODEL_ACKED_FILLER=1 (diagnostic): the rest from the measured rate, acknowledged, as before C-139.
        if std::env::var_os("NETMODEL_ACKED_FILLER").is_some() {
            (extra - extra_beat * 1000.0 / BEAT_MS).max(0.0)
        } else {
            let n = (s.ack_only * total_s).round() as usize;
            for i in 0..n {
                q.push(Ev((i as f64 + 0.5) * 1000.0 / s.ack_only.max(1e-9), Kind::Down(usize::MAX - 1)));
            }
            0.0
        }
    } else {
        extra
    };
    for i in 0..(extra * total_s).round() as usize {
        let t = (i as f64 + 0.5) * 1000.0 / extra.max(1e-9);
        let v = (t / BEAT_MS).ceil() as usize;
        if extra_reliable && v < beats {
            q.push(Ev(t, Kind::Down(pid_view.len())));
            pid_view.push(v);
            left[v] += 1;
        } else {
            q.push(Ev(t, Kind::Down(usize::MAX)));
        }
    }
    if s.foreign_rate > 0.0 && s.lines.is_none() {
        for i in 0..(s.foreign_rate * total_s).round() as usize {
            q.push(Ev((i as f64 + 0.25) * 1000.0 / s.foreign_rate, Kind::Foreign));
        }
    }
    // Each payload's earliest arrival over all its copies (on a reordering link a later copy can come first).
    let mut pid_first = vec![f64::INFINITY; pid_view.len()];
    let mut pid_acked = vec![false; pid_view.len()];
    let mut pid_sent = vec![false; pid_view.len()];
    let mut dgs: Vec<Dg> = Vec::new();
    let mut unresolved: BTreeSet<usize> = BTreeSet::new(); // the payload's datagrams neither acked nor counted lost
    let mut counted: BTreeMap<usize, (bool, usize)> = BTreeMap::new(); // counted lost: (by time, distance)
    let mut checking: BTreeSet<usize> = BTreeSet::new();
    let mut largest_acked: Option<usize> = None;
    let mut done = vec![0.0f64; beats];
    let mut last_arrival = 0.0f64;
    let mut arrived: BinaryHeap<std::cmp::Reverse<(u64, usize)>> = BinaryHeap::new();
    let mut newest_in: Option<usize> = None;
    let mut ack_due = f64::NEG_INFINITY;
    // The client acks at once on a datagram out of turn (NetChannel::Receive: not the one after the newest so far, a gap
    // or a late one), else after its ack delay. On a link that reorders, most acks go at once: more samples, and the
    // first to arrive are the quick ones (lab, 120 ms jitter: srtt 63.5 ms over the game, var 16). The sends' arrival
    // times are known in send order, so a datagram is out of turn when the one before it isn't in yet (gap), and it makes
    // each earlier one still on its way late. Only on the client's link to the server: a lockstep link's acks wait for
    // the send delay and leave with the next flush (stream_hold), and the native games fit that (with the rule there,
    // native frozen time fell to 0.5x the lab's). NETMODEL_ACK_LATER=1 (diagnostic): every ack after the delay.
    let ack_at_once = s.stream_hold == 0.0 && std::env::var_os("NETMODEL_ACK_LATER").is_none();
    let mut on_way: VecDeque<(usize, f64)> = VecDeque::new(); // recent datagrams (seq, arrival), for the late rule
    let mut out_of_turn: BTreeSet<usize> = BTreeSet::new();
    let key = |x: f64| (x * 1000.0).max(0.0) as u64;
    // NETMODEL_CHANLOG=<file> (diagnostic): the wire's channel state every 10 ms, as the bench's chanlog= writes the
    // server channel's: time, sent, lost, spurious, timeouts (counts so far), backoff, allowance, eighths, rto, srtt.
    let mut chan_log = std::env::var("NETMODEL_CHANLOG").ok().and_then(|f| std::fs::File::create(f).ok());
    let mut chan_log_at = 0.0f64;
    while let Some(Ev(t, kind)) = q.pop() {
        if let Some(f) = chan_log.as_mut() {
            if t >= chan_log_at {
                use std::io::Write;
                let c = LOSS_COUNTS.with(|c| *c.borrow());
                let _ = writeln!(f, "{:.1} {} {} {} {} {} {} {} {:.1} {:.1}", t, c[3], c[0] + c[1] + c[2], c[4], c[5], backoff, thr, eighths, rto, srtt);
                chan_log_at = t + 10.0;
            }
        }
        match kind {
            Kind::Down(pid) => {
                // usize::MAX - 1: an ack-only datagram of the server's (on the loss chain, never acknowledged).
                let (pid, no_ack) = if pid == usize::MAX - 1 { (usize::MAX, true) } else { (pid, false) };
                if pid != usize::MAX {
                    if pid_acked[pid] {
                        continue; // acked through another copy meanwhile: nothing to send
                    }
                    if !pid_sent[pid] {
                        pid_sent[pid] = true;
                        if s.repeats > 0 {
                            q.push(Ev(t + s.repeat_gap, Kind::Repeat(pid, 0)));
                        }
                    }
                }
                let seq = dgs.len();
                let lost = match &s.lines {
                    Some(l) => l[0].at(t) || l[1].at(t + link.latency / 2.0),
                    None => down_chain.step(&mut rng),
                };
                let mut arrive = f64::INFINITY;
                if !lost {
                    let mut a = seen(t + calib.eps_server + sample(&ow, &mut rng));
                    if !link.reorder {
                        a = a.max(last_arrival);
                        last_arrival = a;
                    }
                    arrive = a;
                    if !no_ack {
                        arrived.push(std::cmp::Reverse((key(a), seq)));
                    }
                    if pid != usize::MAX && a < pid_first[pid] {
                        pid_first[pid] = a;
                    }
                    // An ack-only datagram asks for no acknowledgement (NetChannel::Receive arms one only without
                    // kFlagAckOnly), at once or later; its sequence still leaves a gap until it is in.
                    if !no_ack && a > ack_due {
                        ack_due = a + s.ack_delay;
                        q.push(Ev(ack_due, Kind::AckSend));
                    }
                    if ack_at_once && !no_ack {
                        if seq > 0 && dgs[seq - 1].arrive > a && out_of_turn.insert(seq) {
                            q.push(Ev(a, Kind::AckSend));
                        }
                        for &(e, ae) in on_way.iter() {
                            if ae.is_finite() && ae > a && out_of_turn.insert(e) {
                                q.push(Ev(ae, Kind::AckSend));
                            }
                        }
                    }
                }
                if ack_at_once && !no_ack {
                    on_way.push_back((seq, arrive));
                    while on_way.len() > 256 || on_way.front().is_some_and(|&(_, ae)| ae.is_finite() && ae < t) {
                        let (e, _) = on_way.pop_front().unwrap();
                        out_of_turn.remove(&e);
                    }
                }
                dgs.push(Dg { sent: t, pid, arrive });
                LOSS_COUNTS.with(|c| c.borrow_mut()[3] += 1);
                if pid != usize::MAX {
                    unresolved.insert(seq);
                    // The channel checks each datagram's age against the timeout with the backoff in force at the check
                    // (NetChannel::DetectLoss), not the one in force when it was sent: the first check is at the plain
                    // timeout, and Timeout puts it off while a backoff is up.
                    q.push(Ev(t + rto.min(2000.0), Kind::Timeout(seq)));
                }
            }
            Kind::AckSend => {
                while let Some(std::cmp::Reverse((a, seq))) = arrived.peek().copied() {
                    if a as f64 / 1000.0 > t {
                        break;
                    }
                    arrived.pop();
                    newest_in = Some(newest_in.map_or(seq, |n: usize| n.max(seq)));
                }
                if let Some(n) = newest_in {
                    LOSS_COUNTS.with(|c| c.borrow_mut()[7] += 1);
                    let lost = match &s.lines {
                        Some(l) => l[2].at(t) || l[3].at(t + link.latency / 2.0),
                        None => up_chain.step(&mut rng),
                    };
                    if !lost {
                        q.push(Ev(t + calib.eps_server + sample(&ow, &mut rng), Kind::AckIn(t, n)));
                    }
                }
            }
            Kind::AckIn(u, newest) => {
                // NetChannel::AckDown samples the round trip only on a datagram neither acked nor counted lost: one held
                // up past the timeout or the time rule leaves the estimate, which keeps it (and the timeout) low on a
                // link with heavy jitter (lab, 120 ms: srtt 60-71 ms, var 11-26). NETMODEL_RTT_LOST=1 (diagnostic): the
                // old rule, which also sampled datagrams already counted lost.
                if live_rtt && largest_acked.is_none_or(|l| newest > l) && dgs[newest].arrive.is_finite()
                    && (rtt_from_lost || unresolved.contains(&newest)) {
                    let latest = t - dgs[newest].sent;
                    let adjusted = latest - (u - dgs[newest].arrive).clamp(0.0, 25.0);
                    if samples == 0 {
                        srtt = adjusted;
                        svar = adjusted / 2.0;
                    } else {
                        svar = 0.75 * svar + 0.25 * (srtt - adjusted).abs();
                        srtt = 0.875 * srtt + 0.125 * adjusted;
                    }
                    latest_rtt = adjusted;
                    samples += 1;
                    rto = (srtt + (4.0 * svar).max(1.0) + 25.0).clamp(s.min_rto, 2000.0);
                    let rule = eighths / 8.0 * time_rule_rtt(srtt, latest_rtt);
                    WIRE_TIMERS.with(|w| {
                        let (a, b, n) = w.get();
                        w.set((a + rto, b + rule, n + 1));
                    });
                }
                largest_acked = Some(largest_acked.map_or(newest, |l| l.max(newest)));
                let la = largest_acked.unwrap();
                // What the ack covers: every datagram in by the time it left.
                let acked: Vec<usize> = unresolved.range(..=la).copied().filter(|&q2| dgs[q2].arrive <= u).collect();
                if !acked.is_empty() {
                    if backoff > 0 {
                        // An ack puts the backoff back to 0 (NetChannel::ProcessAcks): whatever is older than the plain
                        // timeout goes at the next check.
                        for &o in unresolved.iter() {
                            if dgs[o].sent + rto <= t {
                                q.push(Ev(t, Kind::Timeout(o)));
                            }
                        }
                    }
                    backoff = 0;
                }
                for &a in &acked {
                    if dgs[a].pid != usize::MAX {
                        pid_acked[dgs[a].pid] = true;
                    }
                }
                for a in acked {
                    unresolved.remove(&a);
                }
                let spurious: Vec<(usize, bool, usize)> =
                    counted.range(..=la).filter(|(&q2, _)| dgs[q2].arrive <= u).map(|(&q2, &(by_time, d))| (q2, by_time, d)).collect();
                for (q2, by_time, d) in spurious {
                    counted.remove(&q2);
                    LOSS_COUNTS.with(|c| c.borrow_mut()[4] += 1);
                    lost_since_spurious = 0;
                    if by_time {
                        eighths = (eighths + 1.0).min(16.0);
                    } else {
                        thr = (d + 1).clamp(thr, 64);
                    }
                }
                let behind: Vec<usize> = unresolved.range(..la).copied().collect();
                let simple = SIMPLE_LOSS_RULES.get().copied().unwrap_or(false);
                for q2 in behind {
                    let d = la - q2;
                    if simple {
                        unresolved.remove(&q2);
                        q.push(Ev(t.max(dgs[q2].sent + 1.125 * rtt), Kind::Down(dgs[q2].pid)));
                    } else if d >= thr {
                        unresolved.remove(&q2);
                        note_lost_with(s.reorder_persist, start_eighths, &mut lost_since_spurious, &mut eighths, &mut thr);
                        counted.insert(q2, (false, d));
                        LOSS_COUNTS.with(|c| c.borrow_mut()[0] += 1);
                        q.push(Ev(t, Kind::Down(dgs[q2].pid)));
                    } else if checking.insert(q2) {
                        q.push(Ev(t.max(dgs[q2].sent + eighths / 8.0 * time_rule_rtt(srtt, latest_rtt)), Kind::Check(q2)));
                    }
                }
                // Counted lost long ago and never acked: forget it (its ack would be outside the ack ranges).
                while let Some((&first, _)) = counted.iter().next() {
                    if la > first + 2000 {
                        counted.remove(&first);
                    } else {
                        break;
                    }
                }
            }
            Kind::Check(seq) => {
                checking.remove(&seq);
                if unresolved.contains(&seq) && largest_acked.is_some_and(|l| l > seq) {
                    if t >= dgs[seq].sent + eighths / 8.0 * time_rule_rtt(srtt, latest_rtt) - 1e-9 {
                        unresolved.remove(&seq);
                        note_lost_with(s.reorder_persist, start_eighths, &mut lost_since_spurious, &mut eighths, &mut thr);
                        counted.insert(seq, (true, 0));
                        LOSS_COUNTS.with(|c| c.borrow_mut()[1] += 1);
                        q.push(Ev(t, Kind::Down(dgs[seq].pid)));
                    } else if checking.insert(seq) {
                        q.push(Ev(dgs[seq].sent + eighths / 8.0 * time_rule_rtt(srtt, latest_rtt), Kind::Check(seq)));
                    }
                }
            }
            Kind::Foreign => {
                let _ = down_chain.step(&mut rng);
            }
            Kind::Repeat(pid, j) => {
                if !pid_acked[pid] {
                    if j == u32::MAX - 1 {
                        LOSS_COUNTS.with(|c| c.borrow_mut()[8] += 1); // a timeout copy sent
                    }
                    q.push(Ev(t, Kind::Down(pid)));
                    if j < u32::MAX - 1 && j + 1 < s.repeats {
                        q.push(Ev(t + s.repeat_gap * f64::from(1u32 << (j + 1)), Kind::Repeat(pid, j + 1)));
                    }
                }
            }
            Kind::Timeout(seq) => {
                if !SIMPLE_LOSS_RULES.get().copied().unwrap_or(false) && unresolved.contains(&seq) {
                    let due = dgs[seq].sent + (rto * f64::from(1u32 << backoff)).min(2000.0);
                    if t + 1e-9 < due {
                        q.push(Ev(due, Kind::Timeout(seq))); // the timeout grew since it was set
                    } else {
                        unresolved.remove(&seq);
                        note_lost_with(s.reorder_persist, start_eighths, &mut lost_since_spurious, &mut eighths, &mut thr);
                        // Counted lost by the timeout: when it proves spurious the channel moves neither its time rule
                        // nor its allowance (NetChannel::AckDown grows them only for losses by time or by distance);
                        // (false, 0) leaves both as they are. Counting it as by time pushed the time rule to its
                        // maximum on a link that reorders (15-16 eighths against the bench's 11-12), above the timeout,
                        // so the model found its losses by timeout and copied them (C-127).
                        // NETMODEL_TIMEOUT_AS_TIME=1 (diagnostic): the old rule.
                        counted.insert(seq, (timeout_as_time, 0));
                        LOSS_COUNTS.with(|c| c.borrow_mut()[2] += 1);
                        q.push(Ev(t, Kind::Down(dgs[seq].pid)));
                        // Everything else as old goes in the same pass; the pass raises the backoff once.
                        let old: Vec<usize> = unresolved.iter().copied().filter(|&o| t - dgs[o].sent >= due - dgs[seq].sent - 1e-9).collect();
                        for &o in &old {
                            unresolved.remove(&o);
                            note_lost_with(s.reorder_persist, start_eighths, &mut lost_since_spurious, &mut eighths, &mut thr);
                            counted.insert(o, (timeout_as_time, 0));
                            LOSS_COUNTS.with(|c| c.borrow_mut()[2] += 1);
                            q.push(Ev(t, Kind::Down(dgs[o].pid)));
                        }
                        // Timeout copies (`timeoutcopy`, the server's --timeout-copy-ms; NETMODEL_TIMEOUT_COPY_MS overrides):
                        // each datagram a timeout resends goes once more g ms later if still unacknowledged, so a resend
                        // lost in the same run of losses needn't wait for the doubled timeout.
                        let g = std::env::var("NETMODEL_TIMEOUT_COPY_MS").ok().and_then(|v| v.parse::<f64>().ok()).unwrap_or(s.timeout_copy);
                        if g > 0.0 {
                            let mut pids: Vec<usize> = vec![dgs[seq].pid];
                            pids.extend(old.iter().map(|&o| dgs[o].pid));
                            pids.sort_unstable();
                            pids.dedup();
                            for pid in pids {
                                LOSS_COUNTS.with(|c| c.borrow_mut()[9] += 1); // a view resent by the timeout, copy queued
                                q.push(Ev(t + g, Kind::Repeat(pid, u32::MAX - 1)));
                            }
                        }
                        backoff = (backoff + 1).min(6);
                        LOSS_COUNTS.with(|c| c.borrow_mut()[5] += 1);
                    }
                }
            }
        }
    }
    for (pid, &f) in pid_first.iter().enumerate() {
        let v = pid_view[pid];
        if f.is_finite() {
            done[v] = done[v].max(f);
            left[v] -= 1;
        }
    }
    // NETMODEL_LOSS_COUNTS=1 (diagnostic): this wire's counters per 3 minutes, as the game channel's CHANSTATS lines
    // (net_GameChannelStatsSec) and the server's link stats give them.
    if std::env::var_os("NETMODEL_LOSS_COUNTS").is_some() {
        LOSS_COUNTS.with(|c| {
            let c = c.borrow();
            let per = 1800.0 / beats as f64;
            eprintln!(
                "wire per 3 minutes: sent {:.0}, lost {:.0} (distance {:.0}, time {:.0}, timeout {:.0}), spurious {:.0}, timeouts {:.0}, resets {:.0}, acks back {:.0}",
                c[3] as f64 * per, (c[0] + c[1] + c[2]) as f64 * per, c[0] as f64 * per, c[1] as f64 * per, c[2] as f64 * per,
                c[4] as f64 * per, c[5] as f64 * per, c[6] as f64 * per, c[7] as f64 * per
            );
            eprintln!("wire end: srtt {:.1} var {:.1} rto {:.1} (live samples {})", srtt, svar, rto, samples);
            eprintln!("timeout copies per 3 minutes: queued {:.0}, sent {:.0}", c[9] as f64 * per, c[8] as f64 * per);
        });
    }
    let mut prev = 0.0f64;
    (0..beats)
        .map(|k| {
            let a = if left[k] == 0 { done[k].max(prev) } else { prev + crate::dist::MISSING_MS };
            prev = a;
            a
        })
        .collect()
}

/// Plays simulate_views through the client's display (`scfa_netbench carrier=display`): (frozen ms a minute, the same
/// from the shown beats less the made-up beats' cover, mean depth target, mean wait from a view's arrival to its beat
/// being shown in beats).
fn display_sim(bench: &str, link: &Link, s: &Server, calib: &Calib) -> Option<((f64, f64, f64, f64), Vec<f64>)> {
    // An hour of views has few freezes, and which datagrams are lost decides them: one hour's frozen time moves by
    // about 1.5 to 1.9 times between seeds (16 % loss: 44-81 ms a minute over five). The average of NETMODEL_SEEDS
    // hours (5) with different seeds; NETMODEL_SEED picks the first.
    let first: u64 = std::env::var("NETMODEL_SEED").ok().and_then(|v| v.parse().ok()).unwrap_or(0x5eed);
    let n: u64 = std::env::var("NETMODEL_SEEDS").ok().and_then(|v| v.parse().ok()).unwrap_or(5).max(1);
    let runs: Vec<((f64, f64, f64, f64), Vec<f64>)> =
        (0..n).filter_map(|i| display_sim_seed(bench, link, s, calib, first.wrapping_add(i))).collect();
    if runs.is_empty() {
        return None;
    }
    let m = runs.len() as f64;
    let delays: Vec<f64> = runs.iter().flat_map(|r| r.1.iter().copied()).collect();
    Some((
        (
            runs.iter().map(|r| r.0 .0).sum::<f64>() / m,
            runs.iter().map(|r| r.0 .1).sum::<f64>() / m,
            runs.iter().map(|r| r.0 .2).sum::<f64>() / m,
            runs.iter().map(|r| r.0 .3).sum::<f64>() / m,
        ),
        delays,
    ))
}

fn display_sim_seed(
    bench: &str,
    link: &Link,
    s: &Server,
    calib: &Calib,
    seed: u64,
) -> Option<((f64, f64, f64, f64), Vec<f64>)> {
    let beats = 36_000; // an hour
    let arrivals = simulate_views(link, s, calib, beats, seed);
    // NETMODEL_VIEW_TAIL=1 (diagnostic): how late the views come past their median, as the lab's beat-*.csv gives it
    // (arrived_s against server_s).
    if std::env::var_os("NETMODEL_VIEW_TAIL").is_some() {
        let mut d: Vec<f64> = arrivals.iter().enumerate().map(|(k, a)| a - k as f64 * BEAT_MS).collect();
        let mut sorted = d.clone();
        sorted.sort_by(|a, b| a.partial_cmp(b).unwrap());
        let med = sorted[sorted.len() / 2];
        for x in d.iter_mut() {
            *x -= med;
        }
        let n = d.len() as f64;
        let f = |a: f64| 100.0 * d.iter().filter(|&&x| x > a).count() as f64 / n;
        eprintln!("view tail past the median: >50 {:.2}% >100 {:.2}% >200 {:.2}% >300 {:.3}% >500 {:.3}%", f(50.0), f(100.0), f(200.0), f(300.0), f(500.0));
        LOSS_COUNTS.with(|c| { let c = c.borrow(); eprintln!("per 3 minutes: sent {:.0}, counted lost by distance {:.0}, by time {:.0}, by timeout {:.0}", c[3] as f64 / 20.0, c[0] as f64 / 20.0, c[1] as f64 / 20.0, c[2] as f64 / 20.0); });
    }
    let mut text = String::with_capacity(beats * 24);
    for (k, a) in arrivals.iter().enumerate() {
        text.push_str(&format!("{} {:.3} {:.3}\n", k, k as f64 * BEAT_MS, a));
    }
    let path = std::env::temp_dir().join(format!("netmodel-views-{}-{:x}-{:x}.txt", std::process::id(), seed_of(link, s), seed));
    std::fs::write(&path, text).ok()?;
    let out = std::process::Command::new(bench)
        .arg("carrier=display")
        .arg(format!("arrivals={}", path.display()))
        .arg(format!("net_ClientInterp={}", s.interp as i32))
        .arg(format!("net_ClientInterpAdaptive={}", s.adaptive as i32))
        .arg(format!("net_ClientInterpTicks={}", s.floor))
        .arg(format!("net_ClientInterpMaxTicks={}", s.max))
        .arg(format!("net_ClientExtrapolateBeats={}", s.synth))
        .output()
        .ok()?;
    let _ = std::fs::remove_file(&path);
    let v: Value = serde_json::from_slice(&out.stdout).ok()?;
    let minutes = beats as f64 * BEAT_MS / 60_000.0;
    let stall = v["display"]["stallSeconds"].as_f64()? * 1000.0 / minutes;
    let shown: Vec<f64> = v["shown"].as_array()?.iter().filter_map(Value::as_f64).collect();
    let cover = if s.interp { f64::from(s.synth) * 0.1 } else { 0.0 }; // 100 ms per made-up beat
    let (_, left, m) = crate::measure::shown_stalls(&shown, cover);
    // How long each beat waited between its view arriving and being shown, in beats, from beat 50 on, as the lab's beat
    // logs give it (shown_s - arrived_s): the display's buffer depth as players see it.
    let waits: Vec<f64> = shown
        .iter()
        .zip(arrivals.iter())
        .skip(50)
        .filter(|(sh, a)| a.is_finite() && **sh >= **a)
        .map(|(sh, a)| (sh - a) / BEAT_MS)
        .collect();
    let wait = if waits.is_empty() { f64::NAN } else { waits.iter().sum::<f64>() / waits.len() as f64 };
    // Each real beat's delay from its server time (k beats) to its first moment on screen, from beat 50 on.
    let delays: Vec<f64> =
        shown.iter().enumerate().skip(50).filter(|(_, sh)| **sh >= 0.0).map(|(k, sh)| sh - k as f64 * BEAT_MS).collect();
    Some(((stall, if m > 0.0 { left / m } else { f64::NAN }, v["display"]["meanTarget"].as_f64()?, wait), delays))
}

fn seed_of(link: &Link, s: &Server) -> u64 {
    (link.loss * 1e6) as u64 ^ ((link.burst * 1e3) as u64) << 20 ^ ((link.latency * 10.0) as u64) << 40 ^ s.view as u64
}

const SERVER_PAYLOAD: f64 = 1168.0; // a datagram's 1,200 bytes less the channel's header and tag
const SERVER_OVERHEAD: f64 = 32.0 + 28.0; // the channel's header and tag, and IP and UDP

/// P(Bin(n, p) >= k), summed in logs.
fn binomial_at_least(n: u32, p: f64, k: u32) -> f64 {
    if p <= 0.0 {
        return 0.0;
    }
    if p >= 1.0 {
        return 1.0;
    }
    let ln_choose = |n: u32, i: u32| -> f64 { (1..=i).map(|j| ((n - i + j) as f64).ln() - (j as f64).ln()).sum() };
    let below: f64 = (0..k).map(|i| (ln_choose(n, i) + i as f64 * p.ln() + (n - i) as f64 * (1.0 - p).ln()).exp()).sum();
    (1.0 - below).clamp(0.0, 1.0)
}

/// How many datagrams a view takes, by the log-normal size the server's views have: (datagrams, weight).
fn view_datagrams(s: &Server) -> Vec<(f64, f64)> {
    let sigma = s.spread.max(0.0);
    let mu = s.view.max(1.0).ln() - sigma * sigma / 2.0;
    // 40 equal-probability bins of the log-normal, by the inverse normal CDF at their midpoints.
    let mut out: Vec<(f64, f64)> = Vec::new();
    for i in 0..40 {
        let q = (i as f64 + 0.5) / 40.0;
        let size = (mu + sigma * inverse_normal(q)).exp();
        let n = (size / SERVER_PAYLOAD).ceil().max(1.0);
        if let Some(e) = out.iter_mut().find(|e| e.0 == n) {
            e.1 += 1.0 / 40.0;
        } else {
            out.push((n, 1.0 / 40.0));
        }
    }
    out
}

/// Acklam's rational approximation of the inverse normal CDF (good to 1e-9).
fn inverse_normal(p: f64) -> f64 {
    let a = [-3.969683028665376e+01, 2.209460984245205e+02, -2.759285104469687e+02, 1.383577518672690e+02, -3.066479806614716e+01, 2.506628277459239e+00];
    let b = [-5.447609879822406e+01, 1.615858368580409e+02, -1.556989798598866e+02, 6.680131188771972e+01, -1.328068155288572e+01];
    let c = [-7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e+00, -2.549732539343734e+00, 4.374664141464968e+00, 2.938163982698783e+00];
    let d = [7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e+00, 3.754408661907416e+00];
    let pl = 0.02425;
    if p < pl {
        let q = (-2.0 * p.ln()).sqrt();
        (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) / ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0)
    } else if p <= 1.0 - pl {
        let q = p - 0.5;
        let r = q * q;
        (((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q / (((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1.0)
    } else {
        -inverse_normal(1.0 - p)
    }
}

/// P(a run of lost datagrams is r long), geometric with mean b: (1 - 1/b)^(r - 1) / b, up to 60.
fn run_lengths(link: &Link) -> Vec<(f64, f64)> {
    let a = 1.0 / link.burst.max(1.0);
    (1..=60).map(|r| (r as f64, (1.0 - a).powi(r - 1) * a)).filter(|(_, w)| *w > 1e-12).collect()
}

/// How long a lost datagram takes to come back once the loss started: the first datagram after the run of losses
/// leaves R g later (g the gap between datagrams on this link), its ack is back a round trip and the ack delay after
/// that, and loss detection resends at once, no sooner than 9/8 RTT; a resend lost too costs another such cycle, with
/// the next datagram one gap later. Returns (time, weight) pairs.
fn recovery(link: &Link, gap: f64, ack: f64, first: f64) -> Vec<(f64, f64)> {
    let rtt = link.rtt();
    let cycle = (1.125 * rtt).max(gap + rtt + ack);
    let mut out = Vec::new();
    let mut t = (1.125 * rtt).max(first + rtt + ack);
    let mut left = 1.0;
    for _ in 0..8 {
        let steps = t / gap.max(1.0) * link.share + 1.0;
        let again = link.loss_after_loss(steps);
        out.push((t, left * (1.0 - again)));
        left *= again;
        t += cycle;
    }
    out
}

/// A view's delay: D_v = eps + delta when none of its n datagrams is lost (probability (1 - p)(1 - c)^(n - 1)); when one
/// is, the run of losses from it is R datagrams long (geometric, mean b) and the view waits for the recovery above,
/// with g = 1000 / (10 n + extra) ms between the link's datagrams. Returns the law of D_v, and per view size
/// (datagrams, weight, the law of eps + delta + X_R).
fn view_delay(link: &Link, s: &Server, calib: &Calib) -> (Dist, Vec<(f64, f64, Dist)>) {
    let ow = link.one_way_dist();
    let mut d = Dist::empty();
    let mut runs = Vec::new();
    for (n, w) in view_datagrams(s) {
        let gap = 1000.0 / s.down_rate.unwrap_or(10.0 * n + calib.server_extra_down);
        let ok = link.none_lost(n);
        d.add_shifted(&ow, calib.eps_server, w * ok);
        let mut late = Dist::empty();
        for (r, wr) in run_lengths(link) {
            for (t, wt) in recovery(link, gap, s.ack_delay, r * gap) {
                late.add_shifted(&ow, calib.eps_server + t, wr * wt);
            }
        }
        for (x, y) in d.pmf.iter_mut().zip(late.pmf.iter()) {
            *x += w * (1.0 - ok) * y;
        }
        runs.push((n, w, late));
    }
    (d, runs)
}

/// An order's way up: sent at once, D = eps + delta; a lost one (probability p) comes back after the recovery, the
/// client's next datagram leaving u ~ U(0, g) later and the ones after it g apart, g = 1000 / (the client's rate).
/// With `timers` (the channel's mean resend timeout and time rule, from the views' wire: the link is the same both
/// ways) one that is only late goes again too: the server acknowledges the client's next datagram at once (it comes
/// out of turn), the client counts the order lost by time once that acknowledgement is in and the time rule has passed,
/// or at the timeout, and the copy takes a trip of its own, D = eps + min(X, min(RTO, max(rule, u + R)) + Y), X and Y
/// one-way draws and R a round trip. On a link with 120 ms of jitter one draw in 37 is more than 300 ms late; the lab's
/// orders reached the screen 540-732 ms at the 99th percentile where the order sent once gave 782.
fn order_up(link: &Link, s: &Server, calib: &Calib, timers: Option<(f64, f64)>) -> Dist {
    let ow = link.one_way_dist();
    let p = link.loss;
    let mut d = Dist::empty();
    match timers {
        Some((rto, rule)) => {
            let cdf = ow.cdf();
            let gap = 1000.0 / calib.client_up;
            let mut rng = Rng::new(0x0de5);
            let n = 200_000;
            for _ in 0..n {
                let x = sample(&cdf, &mut rng);
                let u = rng.unit() * gap;
                let r = sample(&cdf, &mut rng) + sample(&cdf, &mut rng) + 2.0 * calib.eps_server;
                let y = sample(&cdf, &mut rng);
                let t = rto.min(rule.max(u + r));
                d.add_point(calib.eps_server + x.min(t + y), (1.0 - p) / n as f64);
            }
        }
        None => d.add_shifted(&ow, calib.eps_server, 1.0 - p),
    }
    let gap = 1000.0 / calib.client_up;
    let steps = 20;
    for j in 0..steps {
        let u = (j as f64 + 0.5) * gap / steps as f64;
        for (r, wr) in run_lengths(link) {
            for (t, wt) in recovery(link, gap, s.ack_delay, u + (r - 1.0) * gap) {
                d.add_shifted(&ow, calib.eps_server + t, p / steps as f64 * wr * wt);
            }
        }
    }
    d
}

/// Client-server, the formulas of "The model": the display's depth
///   d = clamp(ceil((Q95(A) - Q50(A)) / 100 + 0.3), floor, max), A the views' head-of-line lateness,
/// an order on screen after O = D_up + W + T_s + q + Q50 + 100 d + F (W ~ U(0, 100) the wait for the next tick,
/// q the quickest view, Q50 the median lateness: the display holds d views behind the newest one in, F ~ U(0, 16.7)
/// the frame), and the picture still for
///   600 n p/b E[(eps + delta + X_R - q - Q50 - 100 (d + s))+] ms a minute (s made-up beats; s = 0 for the real views
///   alone), X_R the recovery of a run of R lost datagrams.
pub fn server(link: &Link, s: &Server, calib: &Calib, event: Option<&Event>) -> ServerPrediction {
    let (dv, runs) = view_delay(link, s, calib);
    let a = dv.hol(BEAT_MS);
    let q = calib.eps_server + link.quickest();
    let late = a.shift(-q);
    let (q50, q95) = (late.quantile(0.5), late.quantile(0.95));
    // The depth follows the last 200 views: d = ceil((Q95_w - Q50) / 100 + 0.3) rises past k - 1 when the window's
    // 95th percentile passes Q50 + 100 (k - 1.3), that is when 10 or more of its 200 views are that late:
    //   P(d >= k) = P(Bin(200, P(A - q > Q50 + 100 (k - 1.3))) >= 10).
    let mut depth_p = vec![0.0; 11];
    if !s.interp {
        depth_p[0] = 1.0;
    } else if !s.adaptive {
        depth_p[s.floor.clamp(0, 10) as usize] = 1.0;
    } else {
        let mut at_least = vec![0.0; 12];
        for k in 0..=11usize {
            at_least[k] = if k <= 1 {
                1.0
            } else {
                binomial_at_least(200, late.tail(q50 + BEAT_MS * (k as f64 - 1.3)), 10)
            };
        }
        for k in 1..=10usize {
            let p = at_least[k] - at_least[k + 1];
            let d = (k as i32).clamp(s.floor, s.max) as usize;
            depth_p[d] += p.max(0.0);
        }
    }
    let depth: f64 = depth_p.iter().enumerate().map(|(k, p)| k as f64 * p).sum();
    let synth = if s.interp { s.synth } else { 0 };
    let up = order_up(link, s, calib, None);
    let base = up.convolve(&Dist::uniform(0.0, BEAT_MS)).convolve(&Dist::uniform(0.0, 1000.0 / 60.0));
    let mut o = Dist::empty();
    let (mut stall_real, mut stall) = (0.0, 0.0);
    for (k, &w) in depth_p.iter().enumerate() {
        if w <= 1e-9 {
            continue;
        }
        // The display holds d views behind the newest one in, so it runs d beats behind the usual arrival, q + Q50.
        let shifted = base.shift(calib.server_tick_ms + q + q50 + BEAT_MS * k as f64);
        for (x, y) in o.pmf.iter_mut().zip(shifted.pmf.iter()) {
            *x += w * y;
        }
        // Each run of losses stalls the picture once, by its first view's lateness past what the display holds:
        // 600 n p/b runs a minute (a run starts at a datagram with probability (1 - p) c = p / b).
        for (n, wn, late) in &runs {
            let per_min = 600.0 * n * link.loss / link.burst.max(1.0);
            stall_real += w * wn * per_min * late.excess(q + q50 + BEAT_MS * k as f64);
            stall += w * wn * per_min * late.excess(q + q50 + BEAT_MS * (k as i32 + synth) as f64);
        }
    }
    let views_per_s = 10.0;
    let datagrams: f64 = view_datagrams(s).iter().map(|(n, w)| n * w).sum();
    let resent = 1.0 + link.loss; // a lost datagram goes again about once
    let mut out = ServerPrediction {
        view_p50: dv.quantile(0.5),
        view_p99: dv.quantile(0.99),
        depth,
        depth_p,
        lateness_q50: q50,
        lateness_q95: q95,
        order_p50: o.quantile(0.5),
        order_p99: o.quantile(0.99),
        order_q: qs().iter().map(|&q| o.quantile(q)).collect(),
        stall_real_per_min: stall_real,
        stall_per_min: stall,
        down_kbs: views_per_s * (s.view + datagrams * SERVER_OVERHEAD) * resent / 1000.0,
        // An ack datagram for each view, and each order in its own datagram.
        up_kbs: (views_per_s * (SERVER_OVERHEAD + 12.0) + s.apm / 60.0 * (70.0 + SERVER_OVERHEAD)) * resent / 1000.0,
        ..Default::default()
    };
    if let Some(bench) = DISPLAY_BENCH.get() {
        WIRE_TIMERS.with(|w| w.set((0.0, 0.0, 0)));
        if let Some((sim, delays)) = display_sim(bench, link, s, calib) {
            out.sim = Some(sim);
            // The order on screen from the display itself: the way up, the wait for the next tick and the frame (base),
            // the server's tick, and each beat's delay from its server time to the screen as the client's display
            // code showed the model's views. The depth formula above misjudges the display's depth when losses come in
            // runs (4.4 beats against the display's 3.3 and the lab's 3.3 at 12 % in runs of 4) and at steady loss
            // (2.1 against 2.5 and 2.5 at 12 %). NETMODEL_ORDER_FORMULA=1 keeps the formula.
            if !delays.is_empty() && std::env::var_os("NETMODEL_ORDER_FORMULA").is_none() {
                let mut d = Dist::empty();
                let w = 1.0 / delays.len() as f64;
                for x in &delays {
                    d.add_point(*x, w);
                }
                // The way up with a late order's copy, the channel's timers as the views' wire had them on average.
                // NETMODEL_UP_ONCE=1 (diagnostic): an order goes again only when lost, as before.
                let (rto_sum, rule_sum, n) = WIRE_TIMERS.with(|w| w.get());
                let base = if n > 0 && std::env::var_os("NETMODEL_UP_ONCE").is_none() {
                    let up = order_up(link, s, calib, Some((rto_sum / n as f64, rule_sum / n as f64)));
                    up.convolve(&Dist::uniform(0.0, BEAT_MS)).convolve(&Dist::uniform(0.0, 1000.0 / 60.0))
                } else {
                    base.clone()
                };
                let o = base.convolve(&d).shift(calib.server_tick_ms);
                out.order_p50 = o.quantile(0.5);
                out.order_p99 = o.quantile(0.99);
                out.order_q = qs().iter().map(|&q| o.quantile(q)).collect();
            }
        }
    }
    if let Some(ev) = event {
        if ev.outage_ms > 0.0 {
            // Views stop for T; the first one after the outage comes about 50 ms + L after its end (the server resends
            // all in flight when the client's first datagram arrives), and the display covers 100 (d + s) of it.
            let back = ev.outage_ms + 50.0 + link.latency;
            out.event_stall_ms = Some((back - BEAT_MS * (depth.round() as i32 + synth) as f64).max(0.0));
            out.event_catchup_s = Some(ev.outage_ms / 1000.0 / 0.15);
        }
        if ev.burst_bytes > 0.0 {
            // The order goes up alone: the views don't wait, the orders behind it do.
            let line = if link.bandwidth_kbps > 0.0 { link.bandwidth_kbps * SERVER_PAYLOAD / (SERVER_PAYLOAD + SERVER_OVERHEAD) } else { f64::INFINITY };
            out.event_order_wait_ms = Some(ev.burst_bytes * 8.0 / line);
            out.event_stall_ms.get_or_insert(0.0);
        }
    }
    out
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn gilbert_elliott_long_run_loss() {
        // Draw the chain as the bench's Wire does and compare its loss rate and loss-after-loss with the formulas.
        let link = Link { loss: 0.03, burst: 2.0, ..Default::default() };
        let (a, c) = (1.0 / link.burst, link.loss / link.burst / (1.0 - link.loss));
        let mut rng = Rng::new(3);
        let mut bad = false;
        let (mut lost, mut pairs, mut lost_after_lost) = (0usize, 0usize, 0usize);
        let n = 2_000_000;
        let mut prev = false;
        for _ in 0..n {
            bad = if bad { rng.unit() >= a } else { rng.unit() < c };
            if bad {
                lost += 1;
            }
            if prev {
                pairs += 1;
                if bad {
                    lost_after_lost += 1;
                }
            }
            prev = bad;
        }
        let p = lost as f64 / n as f64;
        assert!((p - 0.03).abs() < 0.002, "loss {}", p);
        let after = lost_after_lost as f64 / pairs as f64;
        assert!((after - link.loss_after_loss(1.0)).abs() < 0.01, "after {} formula {}", after, link.loss_after_loss(1.0));
    }

    #[test]
    fn shipped_resend_schedule() {
        let link = Link { latency: 40.0, ..Default::default() };
        let s = Shipped { send_delay: 25.0, flush: false, fast: false, fast_pings: 1.15, fast_ack: 5.0, ack_delay: 25.0, min_resend: 100.0, max_resend: 1000.0, bias: 25.0, mult: 1.0, rate: 2048.0, backlog: 2048.0, dup_gap: 0.0 };
        let c = shipped_copies(&link, &s);
        // ping = 80 + 20 (the peer's beat leaves 60 ms after ours arrives... the ack's 25 ms first? 100 - 40 = 60 > 25)
        // so ping = 105, base = 130: resends at 130, +260, +520, +1000.
        assert_eq!(c.at[1], 130.0);
        assert_eq!(c.at[2], 390.0);
        assert_eq!(c.at[3], 910.0);
        assert_eq!(c.at[4], 1910.0);
    }

    #[test]
    fn racing_copies_match_a_simulation() {
        // Three copies 30 ms apart over a link that reorders, losses in runs: the formula's F_D against copies drawn
        // one by one (loss chain per datagram, one other datagram between copies).
        let link = Link { latency: 50.0, jitter: 40.0, loss: 0.2, burst: 2.0, share: 1.0, reorder: true, ..Default::default() };
        let c = Copies { at: vec![0.0, 30.0, 60.0], per_ms: 1.0 / 30.0 };
        let d = delivery(&link, &c, 0.0);
        let (a, cc) = (1.0 / link.burst, link.loss / link.burst / (1.0 - link.loss));
        let mut rng = Rng::new(11);
        let n = 400_000;
        let mut late = 0usize;
        let mut bad = rng.unit() < link.loss;
        for _ in 0..n {
            let mut first = f64::INFINITY;
            for (k, t) in c.at.iter().enumerate() {
                if k > 0 {
                    for _ in 0..2 {
                        bad = if bad { rng.unit() >= a } else { rng.unit() < cc };
                    }
                }
                if !bad {
                    first = first.min(t + 10.0 + 80.0 * rng.unit());
                }
            }
            if first > 60.0 {
                late += 1;
            }
            bad = if bad { rng.unit() >= a } else { rng.unit() < cc };
        }
        let sim = late as f64 / n as f64;
        assert!((d.tail(60.0) - sim).abs() < 0.01, "formula {} simulation {}", d.tail(60.0), sim);
    }

    #[test]
    fn first_order_stall_matches_the_recursion_when_losses_are_rare() {
        // Rare late beats freeze the game one at a time: 600 E[(D - lag)+] against the pacing recursion.
        let mut d = Dist::empty();
        d.add_point(50.0, 0.995);
        d.add_point(700.0, 0.005);
        let cdf = d.cdf();
        let mut rng = Rng::new(5);
        let delays: Vec<f64> = (0..200_000).map(|_| sample(&cdf, &mut rng)).collect();
        let (s, _) = pace(&delays, 300.0);
        let per_min = s / (delays.len() as f64 * BEAT_MS / 60_000.0);
        let formula = 600.0 * d.excess(300.0);
        assert!((per_min - formula).abs() / formula < 0.05, "recursion {} formula {}", per_min, formula);
    }

    #[test]
    fn echo_watchdog_drops_at_heavy_loss_only_without_alive_data() {
        // 16 % on every home connection: a crossing loses 1 - 0.84^2; 4 players, 6 links.
        let p = 1.0 - 0.84f64.powi(2);
        let mut link = Link::from_run(&serde_json::json!({"loss": p, "echo": 1}));
        let per_min = echo_drop_ms_per_min(&link, 4) / ECHO_RECONNECT_MS;
        assert!((per_min - 0.362).abs() < 0.005, "{}", per_min);
        link.loss = 1.0 - 0.95f64.powi(2); // 5 %: about one drop in 220 hours
        assert!(echo_drop_ms_per_min(&link, 4) / ECHO_RECONNECT_MS < 1e-3);
        link.loss = p;
        link.alive_data = true;
        assert_eq!(echo_drop_ms_per_min(&link, 4), 0.0);
    }

    #[test]
    fn pacing_without_losses_has_no_stall() {
        let d = vec![40.0; 1000];
        assert_eq!(pace(&d, 100.0), (0.0, 0));
        let mut late = vec![40.0; 1000];
        late[500] = 340.0; // one beat 240 ms past a 100 ms lag
        let (s, p) = pace(&late, 100.0);
        assert!((s - 240.0).abs() < 1e-9 && p == 1, "{} {}", s, p);
    }

    #[test]
    fn acknowledgements_in_the_stream_hold_beats_only_under_loss() {
        // Native ICE, four players, the beat round: with acknowledgements riding ahead of the beats in each ordered
        // stream, a lost one holds the beat behind it, so more beats come late; on a clean line nothing changes.
        let setup = Setup::from_run(&serde_json::json!({"carrier": "channel"})).unwrap();
        let frozen = |loss: f64, acks: bool| {
            let link = Link { latency: 50.0, loss, share: 3.0, reorder: true, ack_round: true, stream_acks: acks, ..Default::default() };
            let p = lockstep(&link, &setup, 4, &Calib::default(), None);
            (crate::measure::at_lag(&p.by_lag_ahead, 500.0), p.wire_bands.clone())
        };
        let (clean_off, _) = frozen(0.0, false);
        let (clean_on, _) = frozen(0.0, true);
        assert_eq!((clean_off, clean_on), (0.0, 0.0));
        // The acknowledgements' own datagrams also find the link's losses sooner, so the time frozen can come out either
        // way (more with the other links' datagrams counted as this link's, as before 2026-12-08; less without them).
        let (_, bands_off) = frozen(0.36, false);
        let (_, bands_on) = frozen(0.36, true);
        assert!(bands_on[0] > bands_off[0] + 0.03, "{:?} {:?}", bands_on, bands_off); // more beats 80-200 ms late
    }

    #[test]
    fn issue_thread_runs_ahead_while_a_beat_is_late() {
        // On time: the same as `pace`, and an order is on screen 500-600 ms after it was given at a 500 ms lag.
        let d = vec![40.0; 2000];
        let (s, p, mut o) = pace_ahead(&d, 500.0, AHEAD_BEATS);
        assert_eq!((s, p), (0.0, 0));
        o.sort_by(|a, b| a.partial_cmp(b).unwrap());
        let med = o[o.len() / 2];
        assert!((med - 550.0).abs() <= 25.0, "{}", med);
        // One beat 3 s late: the thread issues the next beats while it waits, 20 past the last one run and no more,
        // so the orders given during the wait come out up to about 2.5 s later than on time.
        let mut late = d.clone();
        late[1000] = 3040.0;
        let (s2, _, o2) = pace_ahead(&late, 500.0, AHEAD_BEATS);
        let (s1, _) = pace(&late, 500.0);
        assert!((s2 - s1).abs() < 1e-9, "{} {}", s2, s1); // one late beat: the same stall either way
        let worst = o2.iter().cloned().fold(0.0, f64::max);
        assert!(worst > 3000.0 && worst < 3600.0, "{}", worst);
    }
}
