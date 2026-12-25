#!/bin/bash
# takeover.sh <run folder> [stop beat] [quit beat]: one game in which a carried player becomes a simulating one
# (issue #725). Four players and four AIs on Seton's Clutch with scheduled orders: 1001 and 1002 simulate, 1003 is
# carried by 1001 and 1004 by 1002 (test players, scfa_server_probe). 1002 ends at the quit beat as a crash, and 1004
# goes on with 1001. Once 1001 has ejected 1002, a second process starts as 1003: it asks 1001 for the seat kept for
# it, loads the save 1001 sends and simulates from the beat 1001 names.
#   MODE=quit   (default) as above
#   MODE=both   1002 stays in the game, and 1003 asks both simulating players for its seat at beat TAKEAT
#   MODE=dies   as quit, and the process that takes the seat ends as soon as it is admitted: the others eject the
#               seat after STUCK seconds (default 20) and 1003 stays carried
#   MODE=three  1001, 1002 and 1004 simulate, so the state vote of three simulating players is on; only 1003 is
#               carried, and it asks all three for its seat at beat TAKEAT
# BIN is the build folder with headless and scfa_server_probe (built with SCFA_HEADLESS_LIVE=ON), DATA the FAF game
# data folder with faf/bin/init_replay.lua. PLAIN, when set, is a second build folder whose headless also plays the
# recordings back. RATE, when set, is net_RejoinSendRate for every player: the bytes a second the save is sent at
# (default 1048576). All processes run on this machine and talk over loopback.
# shellcheck disable=SC2312 # a log without the line it looks for gives an empty text, which is what is printed then
set -u
O=$1
STOP=${2:-1500}
QBEAT=${3:-400}
BIN=${BIN:?the build folder}
DATA=${DATA:?the game data folder}
MODE=${MODE:-quit}
TAKEAT=${TAKEAT:-300}
STUCK=${STUCK:-20}
HERE=$(cd "$(dirname "$0")" && pwd)
if [ -e "$O" ]; then
  echo "run folder $O exists: pick another"; exit 2
fi
mkdir -p "$O/signal"
python3 "$HERE/matches.py" "$O"
M=$O/match-4p.lua
INIT=(/init "$DATA/faf/bin/init_replay.lua" /nobugreport /nosound)
KEY=$("$BIN/headless" --make-seat-key /rejoinkeyfile "$O/seat-1003.key" | grep -a "seat key:" | awk '{print $3}')
[ -n "$KEY" ] || {
  echo "no seat key was made"; exit 1
}
HOSTS=(1001 1002)
if [ "$MODE" == three ]; then
  HOSTS=(1001 1002 1004)
  echo "MatchCarried = { [1003] = 1001 }" >> "$M"
else
  echo "MatchCarried = { [1003] = 1001, [1004] = 1002 }" >> "$M"
fi
echo "MatchSeatKeys = { [1003] = \"$KEY\" }" >> "$M"
for U in 1001 1002 1003 1004; do
  python3 "$HERE/schedule.py" --profile typical --seconds $((STOP / 10 + 60)) --seed $((101 + (U - 1001) % 3)) \
    --out "$O/orders-$U.txt"
done
declare -A PORT=([1001]=27301 [1002]=27302 [1004]=27304)
declare -A TPORT=([1001]=27401 [1002]=27402 [1004]=27404)
CON="net_PeerFeatures=1;net_RejoinAccept=1"
[ -n "${RATE:-}" ] && CON="$CON;net_RejoinSendRate=$RATE"
# Only the run whose taker dies sets the wait a simulating player allows a taker; the others keep the default (120 s).
LIMIT=()
[ "$MODE" == dies ] && LIMIT=(--live-takeover-seconds "$STUCK")
for U in "${HOSTS[@]}"; do
  Q=()
  [ "$U" == 1002 ] && [ "$MODE" != both ] && [ "$MODE" != three ] && Q=(--live-quit-beat "$QBEAT")
  "$BIN/headless" --label "p$U" --live-match "$M" --live-uid "$U" --live-signal-dir "$O/signal" \
    --live-connect-seconds 120 --orders "$O/orders-$U.txt" --live-host-listen "127.0.0.1:${PORT[$U]}" \
    --order-log "$O/order-$U.csv" --beat-log "$O/beat-$U.csv" --stop-beat "$STOP" --pace 100 --timeout 30 \
    --record "$O/replay-$U.scfareplay" --live-eject-seconds 3 --live-carried-gone-seconds 900 \
    --live-takeover-port "${TPORT[$U]}" "${LIMIT[@]}" "${Q[@]}" \
    "${INIT[@]}" /simworkers 1 /log "$O/player-$U.log" /rejoinkeyfile "$O/key-$U.key" /con "$CON" \
    > "$O/player-$U.out" 2>&1 &
  [ "$U" == 1001 ] && P1001=$!
done
for _ in $(seq 1 120); do
  [ "$(cat "$O"/player-100[124].out 2> /dev/null | grep -a -c 'LIVE: hosting')" == "${#HOSTS[@]}" ] && break
  sleep 1
done
probe() { # uid, its host's port, the other host's port
  TOKEN=$(python3 -c "import sys; sys.path.insert(0, '$HERE'); import profiles; print(profiles.token('$M', $1))")
  "$BIN/scfa_server_probe" --server "127.0.0.1:$2" --uid "$1" --token "$TOKEN" --seconds $((STOP / 10 + 90)) \
    --beat-ms 100 --rate-every 1 --orders "$O/orders-$1.txt" --order-log "$O/order-$1.csv" \
    --beat-log "$O/beat-$1.csv" --fallback-server "127.0.0.1:$3" --fallback-after 3 --resume-views \
    > "$O/probe-$1.out" 2>&1 &
}
probe 1003 27301 27302
P1003=$!
[ "$MODE" == three ] || probe 1004 27302 27301
(
  FROM="1001@127.0.0.1:27401"
  if [ "$MODE" == both ] || [ "$MODE" == three ]; then
    FROM="$FROM,1002@127.0.0.1:27402"
    [ "$MODE" == three ] && FROM="$FROM,1004@127.0.0.1:27404"
    for _ in $(seq 1 2400); do
      [ "$(tail -1 "$O/beat-1001.csv" 2> /dev/null | cut -d, -f1)" -ge "$TAKEAT" ] 2> /dev/null && break
      sleep 0.25
    done
  else
    while kill -0 "$P1001" 2> /dev/null; do
      grep -a -q "LIVE: ejecting player 1002" "$O/player-1001.out" 2> /dev/null && break
      sleep 0.25
    done
    sleep 3
  fi
  "$BIN/headless" --label p1003 --live-match "$M" --live-uid 1003 --live-signal-dir "$O/signal" \
    --live-takeover-from "$FROM" --orders "$O/orders-1003.txt" --order-log "$O/order-1003j.csv" \
    --beat-log "$O/beat-1003j.csv" --stop-beat "$STOP" --pace 100 --timeout 30 \
    --record "$O/replay-1003.scfareplay" --live-carried-gone-seconds 900 \
    "${INIT[@]}" /simworkers 1 /log "$O/player-1003.log" /rejoinkeyfile "$O/seat-1003.key" /con "$CON" \
    > "$O/player-1003.out" 2>&1 &
  J=$!
  if [ "$MODE" == dies ]; then
    for _ in $(seq 1 1200); do
      grep -a -q "TAKEOVER: client .* is admitted" "$O/player-1001.log" 2> /dev/null && break
      sleep 0.1
    done
    kill -9 "$J" 2> /dev/null
    echo "the process that takes the seat was ended as soon as it was admitted"
  else
    # The player's PC stops showing views once its own game plays.
    for _ in $(seq 1 1200); do
      grep -a -q "TAKEOVER: this player takes seat" "$O/player-1003.log" 2> /dev/null && break
      kill -0 "$J" 2> /dev/null || break
      sleep 0.25
    done
    sleep 2
    kill "$P1003" 2> /dev/null
  fi
  wait "$J" 2> /dev/null
) &
wait
SIMS=(1001 1003)
[ "$MODE" == both ] && SIMS=(1001 1002 1003)
[ "$MODE" == dies ] && SIMS=(1001)
[ "$MODE" == three ] && SIMS=(1001 1002 1004 1003)
for U in "${SIMS[@]}"; do
  echo "simulating player $U: $(grep -a 'VERDICT' "$O/player-$U.out" | cut -c1-120)"
  grep -a "takes seat\|simulates from beat\|ejecting\|outvoted\|differ" "$O/player-$U.out" | cut -c1-220
  grep -a "TAKEOVER:" "$O/player-$U.log" | sed 's/^[^T]*TAKEOVER/  TAKEOVER/' | cut -c1-220
  echo "  lines that say the players' games differ: $(grep -a -c 'checksum does not match\|Desync' "$O/player-$U.log")"
done
CARRIED=(1004)
[ "$MODE" == dies ] && CARRIED=(1003 1004)
[ "$MODE" == three ] && CARRIED=()
for U in "${CARRIED[@]}"; do
  echo "carried test player $U: $(grep -a 'views,' "$O/probe-$U.out" | tail -1 | cut -c1-220)"
  echo "  its orders: $(grep -a 'answers:' "$O/probe-$U.out" | tail -1 | cut -c1-200)"
done
gap() { awk -F, 'NR > 2 && $1 >= 50 { d = $2 - prev; if (d > m) { m = d; b = $1 } } { prev = $2 }
  END { printf "%.2f s before beat %s", m, b }' "$1"; }
echo "longest wait between two beats shown, from beat 50 on:"
for F in beat-1001.csv beat-1004.csv beat-1003j.csv; do
  [ -f "$O/$F" ] && echo "  $F: $(gap "$O/$F"), last beat $(tail -1 "$O/$F" | cut -d, -f1)"
done
for U in "${SIMS[@]}"; do
  [ -f "$O/replay-$U.scfareplay" ] || {
    echo "no recording of $U"; continue
  }
  for B in own plain; do
    X=$BIN
    [ "$B" == plain ] && X=${PLAIN:-}
    [ -n "$X" ] || continue
    "$X/headless" --label "$B" --replay "$O/replay-$U.scfareplay" "${INIT[@]}" /log "$O/$B-$U.log" /simworkers 1 \
      --digests "$O/$B-$U.digests" --timeout 10 > "$O/$B-$U.out" 2>&1
    echo "recording of $U played back ($B build): rc=$? $(grep -a 'VERDICT' "$O/$B-$U.out" | tail -1 | cut -c1-120)"
  done
done
[ -f "$O/replay-1003.scfareplay" ] && cmp -s "$O/replay-1001.scfareplay" "$O/replay-1003.scfareplay" &&
  echo "the recordings of 1001 and 1003 are the same file, byte for byte"
md5sum "$O"/*.digests 2> /dev/null | sed "s#$O/##"
