#!/bin/bash
# carried.sh <run folder> <mode> [stop beat]: one game of the carried-players comparison (issue #724).
# Eight players on Seton's Clutch with scheduled orders (schedule.py, typical profile); player 1008 is on a slow PC:
# its game loop takes SLOW ms longer over every beat (default 150, a PC that manages four beats a second).
#   p2pfast  every player simulates in plain lockstep, all eight on fast PCs (the reference)
#   p2p      every player simulates in plain lockstep, 1008 on the slow PC
#   carried  the first SIM players simulate (default 3) and serve the others, who are carried test players
#            (scfa_server_probe); the slow PC's player is one of the carried
# BIN is the build folder with headless and scfa_server_probe (built with SCFA_HEADLESS_LIVE=ON), DATA the FAF game
# data folder with faf/bin/init_replay.lua. All processes run on this machine and talk over loopback.
set -u
O=$1; MODE=$2; STOP=${3:-2400}
BIN=${BIN:?the build folder}; DATA=${DATA:?the game data folder}
SLOW=${SLOW:-150}; SIM=${SIM:-3}
HERE=$(cd "$(dirname "$0")" && pwd)
if [ -e "$O" ]; then echo "run folder $O exists: pick another"; exit 2; fi
mkdir -p "$O/signal"
python3 "$HERE/matches.py" "$O"
M=$O/match-8p.lua
INIT=$DATA/faf/bin/init_replay.lua
for U in 1001 1002 1003 1004 1005 1006 1007 1008; do
  python3 "$HERE/schedule.py" --profile typical --seconds 660 --seed $((101 + (U - 1001) % 3)) \
    --out "$O/orders-$U.txt"
done
SIMS="1001 1002 1003 1004 1005 1006 1007 1008"; CARRIED=""
declare -A HOST OTHER PORT
if [ "$MODE" = carried ]; then
  SIMS=""
  for i in $(seq 1 "$SIM"); do SIMS="$SIMS $((1000 + i))"; PORT[$((1000 + i))]=$((27500 + i)); done
  LINE="MatchCarried = {"; n=0
  for U in $(seq $((1001 + SIM)) 1008); do
    HOST[$U]=$((1001 + n % SIM)); OTHER[$U]=$((1001 + (n + 1) % SIM)); n=$((n + 1))
    CARRIED="$CARRIED $U"; LINE="$LINE [$U] = ${HOST[$U]},"
  done
  echo "$LINE }" >> "$M"
fi
echo "mode $MODE: simulating:$SIMS; carried:$CARRIED; the slow PC takes $SLOW ms longer over a beat"
for U in $SIMS; do
  WORK=0; [ "$MODE" = p2p ] && [ "$U" = 1008 ] && WORK=$SLOW
  LISTEN=""
  [ "$MODE" = carried ] && LISTEN="--live-host-listen 127.0.0.1:${PORT[$U]} --live-carried-gone-seconds 900"
  "$BIN/headless" --label "p$U" --live-match "$M" --live-uid "$U" --live-signal-dir "$O/signal" \
    --live-connect-seconds 180 --orders "$O/orders-$U.txt" $LISTEN --live-beat-work-ms "$WORK" \
    --order-log "$O/order-$U.csv" --beat-log "$O/beat-$U.csv" --link-log "$O/link-$U.csv" --stop-beat "$STOP" \
    --pace 100 --timeout 30 --record "$O/replay-$U.scfareplay" --live-eject-seconds 0 \
    /init "$INIT" /nobugreport /nosound /simworkers 1 /log "$O/player-$U.log" > "$O/player-$U.out" 2>&1 &
done
if [ "$MODE" = carried ]; then
  for i in $(seq 1 180); do
    [ "$(cat "$O"/player-100?.out 2>/dev/null | grep -a -c 'LIVE: hosting')" = "$SIM" ] && break
    sleep 1
  done
  for U in $CARRIED; do
    TOKEN=$(python3 -c "import sys; sys.path.insert(0, '$HERE'); import profiles; print(profiles.token('$M', $U))")
    "$BIN/scfa_server_probe" --server "127.0.0.1:${PORT[${HOST[$U]}]}" --uid "$U" --token "$TOKEN" \
      --seconds $((STOP / 10 + 150)) --beat-ms 100 --rate-every 1 --orders "$O/orders-$U.txt" \
      --order-log "$O/order-$U.csv" --beat-log "$O/beat-$U.csv" \
      --fallback-server "127.0.0.1:${PORT[${OTHER[$U]}]}" --fallback-after 5 --resume-views > "$O/probe-$U.out" 2>&1 &
  done
fi
wait
for U in $SIMS; do
  echo "simulating player $U: $(grep -a 'VERDICT' "$O/player-$U.out" | cut -c1-120)"
done
for U in $CARRIED; do
  grep -a "views late" "$O/probe-$U.out" | cut -c1-200
done
"$BIN/headless" --label own --replay "$O/replay-1001.scfareplay" /init "$INIT" /nobugreport /nosound \
  /log "$O/own-1001.log" /simworkers 1 --timeout 10 > "$O/own-1001.out" 2>&1
echo "recording of 1001 played back: rc=$? $(grep -a 'VERDICT' "$O/own-1001.out" | tail -1 | cut -c1-120)"
python3 "$HERE/carried_report.py" "$O"
