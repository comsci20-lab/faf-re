//! netmodel: the network model of docs/measurements/NETWORK_MEASUREMENTS.md.
//!
//!   netmodel check <bench.jsonl>... [--out <file.json>] [--eps-plain ms] [--eps-channel ms] [--eps-server ms]
//!       every (profile, configuration) cell of tools/netbench runs: the model's prediction from the run's own
//!       network and settings next to what the bench measured, by the same rules as tools/netbench/report.py.
//!   netmodel predict key=value ...
//!       one prediction: setup=retail|tuned|channel|server latency= jitter= loss= burst= players= view= lag= and any
//!       console variable the bench takes (net_SendDelay=10 ...).

mod dist;
mod measure;
mod model;

use model::{Calib, Event, Link, Setup};
use serde_json::{json, Map, Value};
use std::collections::BTreeMap;
use std::fs;

fn r1(x: f64) -> Value {
    if x.is_finite() {
        json!((x * 10.0).round() / 10.0)
    } else {
        Value::Null
    }
}

fn opt(x: Option<f64>) -> Value {
    x.map(r1).unwrap_or(Value::Null)
}

/// A run's line, with its network taken from the runner's profile table where one is given: the bench prints the
/// loss with two decimals (0.005 shows as 0.01), so the table is the exact source.
fn with_profile(r: &Value, profiles: &Value) -> Value {
    let mut r = r.clone();
    if let (Some(p), Some(o)) = (r["profile"].as_str().and_then(|n| profiles.get(n)).cloned(), r.as_object_mut()) {
        for k in ["latency", "jitter", "loss", "burst", "bandwidth"] {
            o.insert(k.into(), p.get(k).cloned().unwrap_or(json!(if k == "burst" { 1.0 } else { 0.0 })));
        }
    }
    r
}

fn lockstep_cell(runs: &[&Value], calib: &Calib, profiles: &Value) -> Value {
    let r = &with_profile(runs[0], profiles);
    let link = Link::from_run(r);
    let setup = Setup::from_run(r).expect("setup");
    let players = r["players"].as_u64().unwrap_or(2) as u32;
    let event = Event::from_run(r, &link);
    let p = model::lockstep(&link, &setup, players, calib, event.as_ref());
    let m = measure::lockstep(runs);
    let lag_rows: Vec<Value> = p
        .by_lag
        .iter()
        .zip(p.by_lag_paced.iter())
        .zip(m.by_lag.iter())
        .map(|(((l, s, pz), (_, sp, pp)), (_, ms, mp))| {
            // "model" is the model played beat by beat (the game's pacing over drawn delays); "formula" the
            // first-order 600 E[(Dmax - lag)+].
            json!({"lag": l, "model": r1(*sp), "model_pauses": r1(*pp), "formula": r1(*s), "formula_pauses": r1(*pz), "measured": r1(*ms), "measured_pauses": r1(*mp)})
        })
        .collect();
    json!({
        "kind": "lockstep",
        "runs": m.runs,
        "model": {
            "hold": r1(p.hold), "p50": r1(p.p50), "p99": r1(p.stream_p99), "p99_alone": r1(p.p99),
            "stall500": r1(measure::at_lag(&p.by_lag_paced, 500.0)), "stall500_formula": r1(measure::at_lag(&p.by_lag, 500.0)),
            "lag_needed": opt(p.lag_needed_paced), "lag_needed_formula": opt(p.lag_needed),
            "copies": r1(p.copies), "datagrams_per_s": r1(p.datagrams_per_s), "event_stall500": opt(p.stall_event_ms),
            "q": p.delivery_q.iter().map(|x| r1(*x)).collect::<Vec<_>>()
        },
        "measured": {
            "p50": r1(m.p50), "p99": r1(m.p99), "stall500": r1(measure::at_lag(&m.by_lag, 500.0)),
            "lag_needed": opt(m.lag_needed), "datagrams_per_s": r1(m.datagrams_per_link_s), "bytes_per_s": r1(m.bytes_per_link_s),
            "stall500_fixed": r1(measure::at_lag(&m.by_lag_fixed, 500.0)), "lag_needed_fixed": opt(m.lag_needed_fixed),
            "q": m.delivery_q.iter().map(|x| r1(*x)).collect::<Vec<_>>()
        },
        "by_lag": lag_rows
    })
}

fn server_cell(runs: &[&Value], calib: &Calib, profiles: &Value) -> Value {
    let r = &with_profile(runs[0], profiles);
    let link = Link::from_run(r);
    let Some(Setup::Server(s)) = Setup::from_run(r) else { panic!("not a server run") };
    let event = Event::from_run(r, &link);
    let p = model::server(&link, &s, calib, event.as_ref());
    let m = measure::server(runs);
    json!({
        "kind": "server",
        "runs": m.runs,
        "model": {
            "view_p50": r1(p.view_p50), "view_p99": r1(p.view_p99), "depth": r1(p.depth),
            "depth_p": p.depth_p.iter().map(|x| json!((x * 1000.0).round() / 1000.0)).collect::<Vec<_>>(),
            "lateness_q50": r1(p.lateness_q50), "lateness_q95": r1(p.lateness_q95),
            "order_p50": r1(p.order_p50), "order_p99": r1(p.order_p99),
            // Frozen ms a minute after the first 20 s, less the made-up beats' cover, as the lab counts it: the
            // model's views through the client's display code when --display ran it, else the formula.
            "stall_per_min": r1(p.sim.map(|x| x.1).unwrap_or(p.stall_per_min)), "stall_formula_per_min": r1(p.stall_per_min),
            "stall_real_per_min": r1(p.stall_real_per_min),
            "down_kbs": r1(p.down_kbs), "up_kbs": r1(p.up_kbs),
            "event_stall": opt(p.event_stall_ms), "event_order_wait": opt(p.event_order_wait_ms),
            "event_catchup_s": opt(p.event_catchup_s),
            "sim_stall_per_min": opt(p.sim.map(|x| x.0)), "sim_stall_left_per_min": opt(p.sim.map(|x| x.1)),
            "sim_depth": opt(p.sim.map(|x| x.2)), "sim_wait": opt(p.sim.map(|x| x.3)),
            "q": p.order_q.iter().map(|x| r1(*x)).collect::<Vec<_>>()
        },
        "measured": {
            "view_p50": r1(m.view_p50), "view_p99": r1(m.view_p99), "mean_target": r1(m.mean_target), "most_target": r1(m.most_target),
            "order_p50": r1(m.order_p50), "order_p99": r1(m.order_p99), "orders_unseen": m.orders_unseen,
            "stall_per_min": r1(m.stall_left_per_min), "stall_display_per_min": r1(m.stall_per_min),
            "stall_real_per_min": r1(m.stall_real_per_min),
            "stall_left_per_min": r1(m.stall_left_per_min), "down_kbs": r1(m.down_kbs), "up_kbs": r1(m.up_kbs),
            "q": m.order_q.iter().map(|x| r1(*x)).collect::<Vec<_>>()
        }
    })
}

fn flag(args: &[String], name: &str) -> Option<String> {
    args.iter().position(|a| a == name).and_then(|i| args.get(i + 1).cloned())
}

fn calib_from(args: &[String]) -> Calib {
    let mut c = Calib::default();
    let f = |n: &str, d: f64| flag(args, n).and_then(|v| v.parse().ok()).unwrap_or(d);
    c.eps_plain = f("--eps-plain", c.eps_plain);
    c.eps_channel = f("--eps-channel", c.eps_channel);
    c.eps_server = f("--eps-server", c.eps_server);
    c.server_tick_ms = f("--server-tick", c.server_tick_ms);
    c
}

fn check(args: &[String]) {
    let calib = calib_from(args);
    let profiles: Value = flag(args, "--profiles")
        .map(|p| serde_json::from_str(&fs::read_to_string(&p).expect("profiles")).expect("profiles json"))
        .unwrap_or(Value::Null);
    let mut runs: Vec<Value> = Vec::new();
    let mut i = 0;
    while i < args.len() {
        if args[i].starts_with("--") {
            i += 2;
            continue;
        }
        let text = fs::read_to_string(&args[i]).unwrap_or_else(|e| panic!("{}: {}", args[i], e));
        runs.extend(text.lines().filter(|l| !l.trim().is_empty()).filter_map(|l| serde_json::from_str(l).ok()));
        i += 1;
    }
    // --reorder-persist <n>: the channel's reordering reset for rows that don't name one (ChannelConfig::reorderPersist;
    // 0 for a bench built before 2026-12-07, whose channel had none).
    if let Some(n) = flag(args, "--reorder-persist").and_then(|v| v.parse::<f64>().ok()) {
        for r in runs.iter_mut() {
            if let Some(o) = r.as_object_mut() {
                o.entry("reorderpersist").or_insert(json!(n));
            }
        }
    }
    // --convar name=value[,name=value]: a console variable's value for rows that don't name it, where the build that
    // made them had another default than the model's (net_DuplicateGapMs=0 for a bench from before 2026-12-07 22:26).
    if let Some(list) = flag(args, "--convar") {
        for kv in list.split(',') {
            let Some((k, v)) = kv.split_once('=') else { continue };
            for r in runs.iter_mut() {
                if let Some(o) = r.as_object_mut() {
                    let c = o.entry("convars").or_insert(json!({}));
                    if let Some(c) = c.as_object_mut() {
                        c.entry(k.to_string()).or_insert(json!(v));
                    }
                }
            }
        }
    }
    let mut cells: BTreeMap<(String, String), Vec<&Value>> = BTreeMap::new();
    for r in &runs {
        let key = (r["profile"].as_str().unwrap_or("?").to_string(), r["config"].as_str().unwrap_or("?").to_string());
        cells.entry(key).or_default().push(r);
    }
    let mut out = Vec::new();
    for ((profile, config), rs) in &cells {
        let carrier = rs[0]["carrier"].as_str().unwrap_or("");
        let mut cell = match carrier {
            "server" => server_cell(rs, &calib, &profiles),
            "plain" | "channel" => lockstep_cell(rs, &calib, &profiles),
            _ => continue,
        };
        let o = cell.as_object_mut().unwrap();
        o.insert("profile".into(), json!(profile));
        o.insert("config".into(), json!(config));
        let m = &cell["measured"];
        let p = &cell["model"];
        if carrier == "server" {
            println!(
                "{:<14} {:<34} order p50 {:>6}/{:<6} p99 {:>6}/{:<6} view p99 {:>6}/{:<6} depth {}({})/{} stall {}({})/{} left {}/{} real {}/{} KB/s {}/{}",
                profile, config, p["order_p50"], m["order_p50"], p["order_p99"], m["order_p99"], p["view_p99"], m["view_p99"],
                p["depth"], p["sim_depth"], m["mean_target"], p["stall_formula_per_min"], p["sim_stall_per_min"], m["stall_display_per_min"],
                p["stall_per_min"], m["stall_per_min"], p["stall_real_per_min"], m["stall_real_per_min"],
                p["down_kbs"], m["down_kbs"]
            );
        } else {
            println!(
                "{:<14} {:<34} p50 {:>6}/{:<6} p99 {:>6}/{:<6} stall@500 {:>7}/{:<7}(formula {}) lag {:>6}/{:<6}(formula {}) dgram/s {}/{}",
                profile, config, p["p50"], m["p50"], p["p99"], m["p99"], p["stall500"], m["stall500"], p["stall500_formula"],
                p["lag_needed"], m["lag_needed"], p["lag_needed_formula"], p["datagrams_per_s"], m["datagrams_per_s"]
            );
        }
        out.push(cell);
    }
    let doc = json!({"calibration": {"eps_plain": calib.eps_plain, "eps_channel": calib.eps_channel, "eps_server": calib.eps_server, "server_tick_ms": calib.server_tick_ms}, "cells": out});
    if let Some(path) = flag(args, "--out") {
        fs::write(&path, serde_json::to_string_pretty(&doc).unwrap()).unwrap();
        eprintln!("wrote {} cells to {}", doc["cells"].as_array().unwrap().len(), path);
    }
}

/// One prediction from key=value arguments, given as a bench run's JSON would hold them.
fn predict(args: &[String]) {
    let mut run = Map::new();
    let mut convars = Map::new();
    let mut setup = "channel".to_string();
    let mut lag = 500.0;
    for a in args {
        let Some((k, v)) = a.split_once('=') else { continue };
        match k {
            "setup" => setup = v.to_string(),
            "lag" => lag = v.parse().unwrap(),
            _ if k.starts_with("net_") => {
                convars.insert(k.into(), json!(v));
            }
            _ => {
                run.insert(k.into(), v.parse::<f64>().map(|x| json!(x)).unwrap_or(json!(v)));
            }
        }
    }
    let (carrier, extra): (&str, Vec<(&str, Value)>) = match setup.as_str() {
        "retail" => ("plain", vec![("net_FastRetransmit", json!("0")), ("net_MaxSendRate", json!("2048")), ("net_MaxBacklog", json!("2048")), ("net_DuplicateGapMs", json!("0"))]),
        "tuned" => ("plain", vec![]),
        "channel" => ("channel", vec![]),
        _ => ("server", vec![]),
    };
    for (k, v) in extra {
        convars.entry(k).or_insert(v);
    }
    run.insert("carrier".into(), json!(carrier));
    if setup != "retail" {
        run.entry("flush").or_insert(json!(1));
    }
    run.insert("convars".into(), Value::Object(convars));
    let run = Value::Object(run);
    let calib = calib_from(args);
    let link = Link::from_run(&run);
    let as_json = args.iter().any(|a| a == "--json");
    if let (Some(n), Setup::Server(s)) = (flag(args, "--views"), Setup::from_run(&run).unwrap()) {
        // The views beat by beat as simulate_views draws them: "<beat> <tick ms> <arrival ms>".
        for (k, a) in model::simulate_views(&link, &s, &calib, n.parse().unwrap(), flag(args, "--seed").map_or(0x5eed, |v| v.parse().expect("--seed"))).iter().enumerate() {
            println!("{} {:.3} {:.3}", k, k as f64 * model::BEAT_MS, a);
        }
        return;
    }
    match Setup::from_run(&run).unwrap() {
        Setup::Server(s) if as_json => {
            let p = model::server(&link, &s, &calib, Event::from_run(&run, &link).as_ref());
            println!("{}", json!({"kind": "server", "order_p50": r1(p.order_p50), "order_p99": r1(p.order_p99),
                "view_p50": r1(p.view_p50), "view_p99": r1(p.view_p99), "depth": r1(p.depth),
                "stall_per_min": r1(p.stall_per_min), "stall_real_per_min": r1(p.stall_real_per_min),
                "sim_stall_per_min": opt(p.sim.map(|x| x.0)), "sim_stall_left_per_min": opt(p.sim.map(|x| x.1)),
                "sim_depth": opt(p.sim.map(|x| x.2)), "sim_wait": opt(p.sim.map(|x| x.3)),
                "down_kbs": r1(p.down_kbs), "up_kbs": r1(p.up_kbs), "event_stall": opt(p.event_stall_ms)}));
        }
        Setup::Server(s) => println!("{:#?}", model::server(&link, &s, &calib, Event::from_run(&run, &link).as_ref())),
        st if as_json => {
            let players = run.get("players").and_then(Value::as_f64).unwrap_or(2.0) as u32;
            let p = model::lockstep(&link, &st, players, &calib, Event::from_run(&run, &link).as_ref());
            let stall = measure::at_lag(&p.by_lag, lag);
            // The game's pacing beat by beat with the issue thread running ahead while it waits (model::pace_ahead):
            // its frozen time and the order on screen. The earlier figures stay beside them: the pacing without the
            // run-ahead ("stall_issue_m") and the order formula lag + 50 + stall / 600 ("order_p50_formula").
            let order = p.order_by_lag.iter().find(|(l, _, _)| (*l - lag).abs() < 0.1).copied().unwrap_or((lag, f64::NAN, f64::NAN));
            println!("{}", json!({"kind": "lockstep", "lag": lag, "p50": r1(p.p50), "p99": r1(p.stream_p99),
                "stall": r1(stall), "stall_paced": r1(measure::at_lag(&p.by_lag_ahead, lag)),
                "stall_issue_m": r1(measure::at_lag(&p.by_lag_paced, lag)),
                "order_p50": r1(order.1), "order_p99": r1(order.2),
                "order_p50_formula": r1(lag + 50.0 + stall / 600.0), "lag_needed": opt(p.lag_needed),
                "datagrams_per_s": r1(p.datagrams_per_s), "event_stall": opt(p.stall_event_ms)}));
        }
        st => {
            let players = run.get("players").and_then(Value::as_f64).unwrap_or(2.0) as u32;
            let p = model::lockstep(&link, &st, players, &calib, Event::from_run(&run, &link).as_ref());
            println!(
                "p50 {:.1} p99 {:.1} stall@{} {:.1} (paced {:.1}) lag needed {:?} (paced {:?}) copies {:.2} datagrams/s {:.1} event {:?}",
                p.p50, p.p99, lag, measure::at_lag(&p.by_lag, lag), measure::at_lag(&p.by_lag_paced, lag),
                p.lag_needed, p.lag_needed_paced, p.copies, p.datagrams_per_s, p.stall_event_ms
            );
            let pc = |v: &[f64]| v.iter().map(|x| format!("{:.3}", 100.0 * x)).collect::<Vec<_>>().join(" / ");
            println!("bands % [80,200) [200,420) [420,900) 900+: simulated {}  formula {}", pc(&p.wire_bands), pc(&p.dist_bands));
        }
    }
}

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    if flag(&args, "--loss-rules").as_deref() == Some("simple") {
        let _ = model::SIMPLE_LOSS_RULES.set(true);
    }
    if let Some(e) = flag(&args, "--eighths") {
        let _ = model::REORDER_EIGHTHS.set(e.parse().expect("--eighths"));
    }
    if let Some(b) = flag(&args, "--display") {
        let _ = model::DISPLAY_BENCH.set(b);
    }
    match args.first().map(String::as_str) {
        Some("check") => check(&args[1..]),
        Some("predict") => predict(&args[1..]),
        _ => {
            eprintln!("usage: netmodel check <bench.jsonl>... [--out f.json] | netmodel predict key=value ...");
            std::process::exit(2);
        }
    }
}
