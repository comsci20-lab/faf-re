//! What the bench measured in a cell (one profile and configuration, every seed), by the same rules as
//! tools/netbench/report.py: delivery percentiles, the pacing recursion over each beat's slowest delivery, bytes.

use crate::model::{lag_needed, lags, pace, pace_fixed, BEAT_MS};
use serde_json::Value;

const MISSING_MS: f64 = 10_000.0;
/// Orders and views of the first 20 s and the last 10 s are left out, as the lab's report does.
const SKIP_START_MS: f64 = 20_000.0;
const SKIP_END_MS: f64 = 10_000.0;
const FRAME_S: f64 = 1.5 / 60.0;

pub fn pct(values: &mut Vec<f64>, q: f64) -> f64 {
    if values.is_empty() {
        return f64::NAN;
    }
    values.sort_by(|a, b| a.partial_cmp(b).unwrap());
    let i = ((q / 100.0 * values.len() as f64).ceil() as usize).clamp(1, values.len()) - 1;
    values[i]
}

fn arr(r: &Value, k: &str) -> Vec<f64> {
    r.get(k).and_then(Value::as_array).map(|a| a.iter().filter_map(Value::as_f64).collect()).unwrap_or_default()
}

fn num(r: &Value, path: &[&str]) -> f64 {
    let mut v = r;
    for k in path {
        v = match v.get(*k) {
            Some(x) => x,
            None => return f64::NAN,
        };
    }
    v.as_f64().unwrap_or(f64::NAN)
}

#[derive(Clone, Debug, Default)]
pub struct LockstepMeasured {
    pub runs: usize,
    pub p50: f64,
    pub p99: f64,
    pub by_lag: Vec<(f64, f64, f64)>,
    pub lag_needed: Option<f64>,
    /// The earlier report's pacing (pace_fixed), for the record.
    pub by_lag_fixed: Vec<(f64, f64, f64)>,
    pub lag_needed_fixed: Option<f64>,
    pub datagrams_per_link_s: f64,
    pub bytes_per_link_s: f64,
    pub delivery_q: Vec<f64>,
}

pub fn lockstep(runs: &[&Value]) -> LockstepMeasured {
    let mut all = Vec::new();
    let mut minutes = 0.0;
    let ls = lags();
    let mut stall = vec![0.0; ls.len()];
    let mut pauses = vec![0usize; ls.len()];
    let mut stall_f = vec![0.0; ls.len()];
    let mut pauses_f = vec![0usize; ls.len()];
    // An outage or a large order holds the network until a moment, whatever is sent: there the delays count from the
    // bench's own sending (pace_fixed); everywhere else from the game's (pace).
    let event = runs.first().is_some_and(|r| {
        num(r, &["burstbytes"]) > 0.0 || r["partitions"].as_array().is_some_and(|a| !a.is_empty())
    });
    let (mut datagrams, mut bytes, mut link_seconds) = (0.0, 0.0, 0.0);
    for r in runs {
        let beats = num(r, &["beats"]) as usize;
        minutes += beats as f64 * BEAT_MS / 60_000.0;
        let mut worst = vec![0.0f64; beats];
        for link in r["links"].as_array().into_iter().flatten() {
            for (k, d) in arr(link, "delay").into_iter().enumerate() {
                if k < beats {
                    worst[k] = worst[k].max(if d < 0.0 { MISSING_MS } else { d });
                }
                if d >= 0.0 {
                    all.push(d);
                }
            }
            datagrams += num(link, &["datagrams"]);
            bytes += num(link, &["bytes"]);
            link_seconds += beats as f64 * BEAT_MS / 1000.0;
        }
        for (i, &lag) in ls.iter().enumerate() {
            let (s, p) = if event { pace_fixed(&worst, lag) } else { pace(&worst, lag) };
            stall[i] += s;
            pauses[i] += p;
            let (s, p) = pace_fixed(&worst, lag);
            stall_f[i] += s;
            pauses_f[i] += p;
        }
    }
    let by_lag: Vec<(f64, f64, f64)> =
        ls.iter().enumerate().map(|(i, &l)| (l, stall[i] / minutes, pauses[i] as f64 * 10.0 / minutes)).collect();
    let by_lag_fixed: Vec<(f64, f64, f64)> =
        ls.iter().enumerate().map(|(i, &l)| (l, stall_f[i] / minutes, pauses_f[i] as f64 * 10.0 / minutes)).collect();
    let mut sorted = all.clone();
    sorted.sort_by(|a, b| a.partial_cmp(b).unwrap());
    let delivery_q = crate::model::qs().iter().map(|&q| pct(&mut sorted, q * 100.0)).collect();
    LockstepMeasured {
        delivery_q,
        runs: runs.len(),
        p50: pct(&mut all.clone(), 50.0),
        p99: pct(&mut all, 99.0),
        lag_needed: lag_needed(&by_lag),
        lag_needed_fixed: lag_needed(&by_lag_fixed),
        by_lag_fixed,
        by_lag,
        datagrams_per_link_s: datagrams / link_seconds,
        bytes_per_link_s: bytes / link_seconds,
    }
}

#[derive(Clone, Debug, Default)]
pub struct ServerMeasured {
    pub runs: usize,
    pub view_p50: f64,
    pub view_p99: f64,
    pub order_p50: f64,
    pub order_p99: f64,
    pub orders_unseen: usize,
    pub stall_per_min: f64,
    pub stall_real_per_min: f64,
    pub stall_left_per_min: f64,
    pub mean_target: f64,
    pub most_target: f64,
    pub down_kbs: f64,
    pub up_kbs: f64,
    pub order_q: Vec<f64>,
}

/// The picture's stalls from the moments real views were first shown (the lab report's beat_figures): gaps past
/// 100 ms by more than a frame and a half, all of them, and less the made-up beats' cover.
pub(crate) fn shown_stalls(shown_ms: &[f64], cover_s: f64) -> (f64, f64, f64) {
    let times: Vec<f64> = shown_ms.iter().filter(|t| **t >= SKIP_START_MS).map(|t| t / 1000.0).collect();
    if times.len() < 10 {
        return (0.0, 0.0, 0.0);
    }
    let (mut all, mut left) = (0.0, 0.0);
    for w in times.windows(2) {
        let stall = (w[1] - w[0]) - 0.1;
        if stall > FRAME_S {
            all += stall;
            left += (stall - cover_s).max(0.0);
        }
    }
    (all * 1000.0, left * 1000.0, (times[times.len() - 1] - times[0]) / 60.0)
}

pub fn server(runs: &[&Value]) -> ServerMeasured {
    let (mut views, mut orders) = (Vec::new(), Vec::new());
    let mut out = ServerMeasured { runs: runs.len(), ..Default::default() };
    let (mut minutes, mut stall, mut real, mut left, mut shown_minutes) = (0.0, 0.0, 0.0, 0.0, 0.0);
    let (mut down, mut up, mut seconds, mut target, mut most) = (0.0, 0.0, 0.0, 0.0, 0.0f64);
    for r in runs {
        let beats = num(r, &["beats"]);
        let end = beats * BEAT_MS - SKIP_END_MS;
        for (k, v) in arr(r, "viewDelay").into_iter().enumerate() {
            let t = k as f64 * BEAT_MS;
            if v >= 0.0 && t >= SKIP_START_MS && t <= end {
                views.push(v);
            }
        }
        let given = arr(r, "orderGiven");
        for (g, o) in given.iter().zip(arr(r, "orderToScreen")) {
            if *g >= SKIP_START_MS && *g <= end {
                if o >= 0.0 {
                    orders.push(o);
                } else {
                    out.orders_unseen += 1;
                }
            }
        }
        let run_minutes = beats * BEAT_MS / 60_000.0;
        minutes += run_minutes;
        stall += num(r, &["display", "stallSeconds"]) * 1000.0;
        // The made-up beats cover 100 ms each (net_ClientExtrapolateBeats, 2 by default; none with the buffer off).
        let interp_on = r.pointer("/interp/enabled").and_then(Value::as_f64).unwrap_or(1.0) != 0.0;
        let synth = if interp_on { r.pointer("/interp/synth").and_then(Value::as_f64).unwrap_or(2.0) } else { 0.0 };
        let (a, l, m) = shown_stalls(&arr(r, "shown"), synth * 0.1);
        real += a;
        left += l;
        shown_minutes += m;
        let secs = num(r, &["seconds"]);
        down += num(r, &["down", "bytes"]);
        up += num(r, &["up", "bytes"]);
        seconds += secs;
        target += num(r, &["display", "meanTarget"]);
        most = most.max(num(r, &["display", "mostTarget"]));
    }
    out.view_p50 = pct(&mut views.clone(), 50.0);
    out.view_p99 = pct(&mut views, 99.0);
    out.order_q = crate::model::qs().iter().map(|&q| pct(&mut orders, q * 100.0)).collect();
    out.order_p50 = pct(&mut orders.clone(), 50.0);
    out.order_p99 = pct(&mut orders, 99.0);
    out.stall_per_min = stall / minutes;
    out.stall_real_per_min = if shown_minutes > 0.0 { real / shown_minutes } else { f64::NAN };
    out.stall_left_per_min = if shown_minutes > 0.0 { left / shown_minutes } else { f64::NAN };
    out.mean_target = target / runs.len() as f64;
    out.most_target = most;
    out.down_kbs = down / seconds / 1000.0;
    out.up_kbs = up / seconds / 1000.0;
    out
}

/// The stall per minute measured at one lag (the bench's 60 s runs: per run is per minute).
pub fn at_lag(by_lag: &[(f64, f64, f64)], lag: f64) -> f64 {
    by_lag.iter().find(|(l, _, _)| (*l - lag).abs() < 0.1).map(|x| x.1).unwrap_or(f64::NAN)
}
