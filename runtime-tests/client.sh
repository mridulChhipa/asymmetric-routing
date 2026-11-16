#!/bin/bash
# Runtime tests, client side. Start runtime-tests/server.sh on the server VM first, then
# on this VM, from the repository root:
#   sudo bash runtime-tests/client.sh
# Results go to runtime-tests/results/<date-time>/, linked as runtime-tests/results/latest.
#
# Loss, reordering and the bottleneck are applied on this VM: to every IPv4
# packet arriving on Link D (server-to-client data) through an ifb device, and
# to everything leaving on LAN A (client-to-server requests and ACKs).
set -uo pipefail

REPO=$(cd -- "$(dirname -- "$0")/.." && pwd)
T="$REPO/runtime-tests"
SERVER=10.10.3.10

# Any of these can be overridden, e.g. sudo LOSS_DOWN="delay 10ms loss 3%" bash runtime-tests/client.sh
LOSS_DOWN=${LOSS_DOWN:-"delay 10ms reorder 25% 50% loss 1%"}
LOSS_UP=${LOSS_UP:-"loss 1%"}
BOTTLENECK=${BOTTLENECK:-"rate 10mbit burst 16k latency 50ms"}
XFER_TIMEOUT=${XFER_TIMEOUT:-600}

[[ $EUID -eq 0 ]] || { echo "run with sudo" >&2; exit 1; }

iface_of() { ip -o -4 addr show | awk -v ip="$1" '{ split($4, a, "/"); if (a[1] == ip) { print $2; exit } }'; }
IF_A=$(iface_of 10.10.1.10)
IF_D=$(iface_of 10.10.4.2)
[[ -n $IF_A && -n $IF_D ]] || { echo "LAN A or Link D address missing: run netcfg/client.sh first" >&2; exit 1; }

OUT="$T/results/$(date +%Y%m%d-%H%M%S)"
mkdir -p "$OUT/server"
ln -sfn "$(basename "$OUT")" "$T/results/latest"
SUMMARY="$OUT/summary.txt"
MAIN_PID=$BASHPID
TCPDUMP_PID=

record() { printf '%s\n' "$*" | tee -a "$SUMMARY"; }
phase() { record ""; record "== $* =="; }

shaping_off() {
  tc qdisc del dev "$IF_D" ingress 2> /dev/null
  tc qdisc del dev "$IF_A" root 2> /dev/null
  ip link del ifb0 2> /dev/null
  return 0
}

# shape_down QDISC ARGS...: QDISC acts on every IPv4 packet arriving on Link D
shape_down() {
  modprobe ifb numifbs=0 &&
    { ip link show ifb0 > /dev/null 2>&1 || ip link add ifb0 type ifb; } &&
    ip link set ifb0 up &&
    tc qdisc add dev "$IF_D" handle ffff: ingress &&
    tc filter add dev "$IF_D" parent ffff: protocol ip matchall action mirred egress redirect dev ifb0 &&
    tc qdisc add dev ifb0 root "$@"
}

capture_start() {  # FILE IFACE FILTER
  tcpdump -i "$2" -nn -s 128 -U -Z root -w "$1" "$3" 2> "$1.err" &
  TCPDUMP_PID=$!
  local _
  for _ in $(seq 50); do
    grep -q 'listening on' "$1.err" 2> /dev/null && return 0
    sleep 0.1
  done
  record "WARN tcpdump did not start: $(cat "$1.err")"
}

capture_stop() {
  sleep 1
  kill -INT "$TCPDUMP_PID" 2> /dev/null
  wait "$TCPDUMP_PID" 2> /dev/null
  TCPDUMP_PID=
}

cleanup() {
  [[ $BASHPID == "$MAIN_PID" ]] || return
  [[ -z $TCPDUMP_PID ]] || kill -INT "$TCPDUMP_PID" 2> /dev/null
  shaping_off
  [[ -z ${SUDO_USER:-} ]] || chown -R "$SUDO_USER:" "$T/results"
}
trap cleanup EXIT
trap 'exit 130' INT TERM

want_md5() { awk -v f="$1" '$2 == f { print $1 }' "$OUT/MD5SUMS"; }

# finish NAME WHO URL FILE STATUS STATUS_OK T0 T1: records one transfer, then deletes its body
finish() {
  local name=$1 who=$2 url=$3 file=$4 status=$5 status_ok=$6 t0=$7 t1=$8
  local body="$OUT/$name.body" secs size mbps md5=bad verdict=FAIL
  secs=$(awk -v a="$t0" -v b="$t1" 'BEGIN { printf "%.1f", b - a }')
  size=$(stat -c %s "$body" 2> /dev/null || echo 0)
  mbps=$(awk -v s="$size" -v t="$secs" 'BEGIN { if (t > 0) printf "%.2f", s * 8 / t / 1e6; else print "-" }')
  [[ -f $body && $(md5sum < "$body" | cut -d' ' -f1) == "$(want_md5 "$file")" ]] && md5=ok
  [[ $status_ok == yes && $md5 == ok ]] && verdict=PASS
  record "$(printf '%-4s %-18s %-4s %-30s %-8s md5=%-3s %6ss %7s Mbit/s' \
    "$verdict" "$name" "$who" "${url#http://}" "$status" "$md5" "$secs" "$mbps")"
  rm -f "$body"
}

# ours NAME URL FILE: this repository's client downloads URL, which serves docroot FILE
ours() {
  local name=$1 url=$2 file=$3 t0 t1 rc
  t0=$(date +%s.%N)
  timeout "$XFER_TIMEOUT" "$REPO/client/run-client" "$url" -o "$OUT/$name.body" \
    --log "$OUT/$name.log" 2> "$OUT/$name.stderr"
  rc=$?
  t1=$(date +%s.%N)
  finish "$name" ours "$url" "$file" "exit=$rc" "$([[ $rc -eq 0 ]] && echo yes)" "$t0" "$t1"
}

# fetch NAME URL FILE: curl downloads URL, which serves docroot FILE
fetch() {
  local name=$1 url=$2 file=$3 t0 t1 code
  t0=$(date +%s.%N)
  code=$(timeout "$XFER_TIMEOUT" curl -sS -o "$OUT/$name.body" -w '%{http_code}' "$url" 2> "$OUT/$name.stderr")
  t1=$(date +%s.%N)
  finish "$name" curl "$url" "$file" "http=$code" "$([[ $code == 200 ]] && echo yes)" "$t0" "$t1"
}

# expect NAME PATH STATUS [FILE [TYPE]]: GET PATH from this repository's server and expect
# STATUS; with FILE, the body must be that docroot file, and with TYPE, the Content-Type.
expect() {
  local name=$1 path=$2 want=$3 file=${4:-} type=${5:-}
  local body="$OUT/$name.body" bare=${2%%\?*} got code ctype verdict=PASS notes=""
  got=$(curl -sS --path-as-is --max-time 30 -o "$body" -w '%{http_code} %{content_type}' \
    "http://$SERVER:8080$path" 2>> "$OUT/paths.stderr")
  code=${got%% *}
  ctype=${got#* }
  [[ $code == "$want" ]] || verdict=FAIL
  if [[ -n $file && $(md5sum < "$body" 2> /dev/null | cut -d' ' -f1) != "$(want_md5 "$file")" ]]; then
    verdict=FAIL
    notes+=", wrong body"
  fi
  if [[ -n $type && $ctype != "$type" ]]; then
    verdict=FAIL
    notes+=", Content-Type '$ctype'"
  fi
  record "$(printf '%-4s %-12s %-32s %2d chars  HTTP %s (want %s)%s' \
    "$verdict" "$name" "$path" "${#bare}" "$code" "$want" "$notes")"
  rm -f "$body"
}

# Every run, so that a pulled source change is compiled; make skips what is up to date.
make -C "$REPO" > "$OUT/make.log" 2>&1 || { cat "$OUT/make.log" >&2; exit 1; }
[[ -z ${SUDO_USER:-} ]] || chown -R "$SUDO_USER:" "$REPO/build"

# The kernel has no socket for this client's ports and would reset the server's replies.
iptables -C OUTPUT -p tcp --sport 61000:65535 --tcp-flags RST RST -j DROP 2> /dev/null ||
  iptables -A OUTPUT -p tcp --sport 61000:65535 --tcp-flags RST RST -j DROP
ethtool -K "$IF_D" gro off 2> /dev/null
ethtool -K "$IF_D" lro off 2> /dev/null
shaping_off

if ! curl -sSf --max-time 10 -o "$OUT/MD5SUMS" "http://$SERVER:8000/MD5SUMS"; then
  echo "cannot fetch http://$SERVER:8000/MD5SUMS: is runtime-tests/server.sh running on the server VM?" >&2
  exit 1
fi
code=$(curl -s --max-time 10 -o /dev/null -w '%{http_code}' "http://$SERVER:8080/index.html")
if [[ $code != 200 ]]; then
  echo "this repository's server on port 8080 answered '$code' instead of 200" >&2
  exit 1
fi

(
  date
  uname -r
  echo "IF_A=$IF_A IF_D=$IF_D"
  ip -br addr
  ip route
  ethtool -k "$IF_D" | grep receive-offload
  iptables -S OUTPUT
  echo "LOSS_DOWN=$LOSS_DOWN"
  echo "LOSS_UP=$LOSS_UP"
  echo "BOTTLENECK=$BOTTLENECK"
) > "$OUT/client-info.txt" 2>&1

record "Runtime tests, $(date). LAN A is $IF_A, Link D is $IF_D."

phase "Clean transfers: baselines for the loss tests"
ours  clean-C-ours-py   "http://$SERVER:8000/big.bin" big.bin
fetch clean-D-curl-ours "http://$SERVER:8080/big.bin" big.bin
ours  clean-E-ours-ours "http://$SERVER:8080/big.bin" big.bin

phase "Request paths of 16 characters and more, this repository's server, clean"
expect short-index  /index.html                      200 index.html text/html
expect path-15      /abcdefghij.txt                  200 abcdefghij.txt text/plain
expect path-16      /abcdefghijk.txt                 200 abcdefghijk.txt text/plain
expect path-17      /abcdefghijkl.txt                200 abcdefghijkl.txt text/plain
expect path-29      /subdirectory/longer-name.txt    200 subdirectory/longer-name.txt text/plain
expect png-24       /images/some-picture.png         200 images/some-picture.png image/png
expect dir-slash    /a-longer-directory/             200 a-longer-directory/index.html text/html
expect dir-noslash  /a-longer-directory              200 a-longer-directory/index.html text/html
expect query        '/abcdefghijk.txt?query=ignored' 200 abcdefghijk.txt text/plain
expect missing-30   /subdirectory/missing-file.txt   404
expect parent-31    /subdirectory/../abcdefghij.txt  403
expect parent-21    /../../abcdefghij.txt            403
# HEAD gives the headers GET would, without a body.
size=$(curl -s --max-time 30 "http://$SERVER:8000/subdirectory/longer-name.txt" | wc -c)
headers=$(curl -sS -I --max-time 30 "http://$SERVER:8080/subdirectory/longer-name.txt" 2>> "$OUT/paths.stderr" | tr -d '\r')
code=$(awk 'NR == 1 { print $2 }' <<< "$headers")
length=$(awk -F': *' 'tolower($1) == "content-length" { print $2 }' <<< "$headers")
verdict=FAIL
[[ $code == 200 && $length == "$size" ]] && verdict=PASS
record "$(printf '%-4s %-12s %-32s %2d chars  HTTP %s, Content-Length %s (want 200, %s)' \
  "$verdict" head-29 "HEAD /subdirectory/longer-name.txt" 29 "$code" "$length" "$size")"
fetch long-curl-ours "http://$SERVER:8080/a-very-large-file-name.bin" a-very-large-file-name.bin
ours  long-ours-ours "http://$SERVER:8080/a-very-large-file-name.bin" a-very-large-file-name.bin

phase "B1, B2: packet logs and tcpdump captures, clean"
capture_start "$OUT/b1-client.pcap" any "tcp and host $SERVER and (port 8000 or port 8082)"
ours  b1-ours-py        "http://$SERVER:8000/big.bin" big.bin
ours  b1b2-ours-ours    "http://$SERVER:8082/big.bin" big.bin
fetch b2-curl-ours      "http://$SERVER:8082/big.bin" big.bin
fetch b2-curl-ours-idx  "http://$SERVER:8082/index.html" index.html
capture_stop

phase "C8, D10, E3: loss and reordering (down: $LOSS_DOWN; up: $LOSS_UP)"
# shellcheck disable=SC2086  # the qdisc parameters are meant to split into words
if shape_down netem $LOSS_DOWN && tc qdisc add dev "$IF_A" root netem $LOSS_UP; then
  ours  C8-ours-py    "http://$SERVER:8000/huge.bin" huge.bin
  fetch D10-curl-ours "http://$SERVER:8080/huge.bin" huge.bin
  ours  E3-ours-ours  "http://$SERVER:8080/huge.bin" huge.bin
  record "$(tc -s qdisc show dev ifb0; tc -s qdisc show dev "$IF_A")"
else
  record "FAIL could not apply netem"
fi
shaping_off

phase "B3, B4, B5: congestion control (down: tbf $BOTTLENECK)"
# shellcheck disable=SC2086
if shape_down tbf $BOTTLENECK; then
  capture_start "$OUT/b3.pcap" "$IF_A" "tcp and dst host $SERVER"
  ours B3-ours-alone "http://$SERVER:8080/huge.bin" huge.bin
  capture_stop

  capture_start "$OUT/b4.pcap" "$IF_A" "tcp and dst host $SERVER"
  ours  B4-ours "http://$SERVER:8080/huge.bin" huge.bin & p1=$!
  fetch B4-curl "http://$SERVER:8000/huge.bin" huge.bin & p2=$!
  wait "$p1" "$p2"
  capture_stop

  capture_start "$OUT/b5.pcap" "$IF_A" "tcp and dst host $SERVER"
  ours  B5-ours-1 "http://$SERVER:8080/huge.bin" huge.bin & p1=$!
  ours  B5-ours-2 "http://$SERVER:8081/huge.bin" huge.bin & p2=$!
  fetch B5-curl-1 "http://$SERVER:8000/huge.bin" huge.bin & p3=$!
  fetch B5-curl-2 "http://$SERVER:8000/huge.bin" huge.bin & p4=$!
  wait "$p1" "$p2" "$p3" "$p4"
  capture_stop
  record "$(tc -s qdisc show dev ifb0)"
else
  record "FAIL could not apply tbf"
fi
shaping_off

phase "Known and not fixed: a --log file that cannot be opened"
timeout 30 "$REPO/client/run-client" "http://$SERVER:8000/index.html" -o "$OUT/logpath.body" \
  --log /nonexistent-dir/client.log 2> "$OUT/logpath.stderr"
rc=$?
record "INFO run-client --log /nonexistent-dir/client.log -> exit $rc (the handout asks for 2; no test in the log covers it)"
rm -f "$OUT/logpath.body"

phase "Server-side files"
for f in server-info.txt srv-8080.log srv-8081.log srv-8082.log srv-8080.err srv-8081.err \
  srv-8082.err srv-8082.pcap tcpdump.err python-8000.log; do
  curl -sSf --max-time 120 -o "$OUT/server/$f" "http://$SERVER:8009/$f" || record "WARN could not fetch $f"
done
record "fetched into $OUT/server"

phase "Analysis"
python3 "$T/analyze.py" "$OUT" 2>&1 | tee -a "$SUMMARY"

record ""
record "all done: $OUT"
