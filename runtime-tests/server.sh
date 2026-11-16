#!/bin/bash
# Runtime tests, server side. On the server VM, from the repository root:
#   sudo bash runtime-tests/server.sh
# Leave it running while runtime-tests/client.sh runs on the client VM, then press Ctrl-C.
#
# Serves runtime-tests/www with python http.server on port 8000 and with this
# repository's server on ports 8080, 8081 and 8082. Port 8082 is also captured
# with tcpdump for the B2 check. Everything recorded here is served on port 8009,
# where client.sh fetches it at the end.
set -euo pipefail

REPO=$(cd -- "$(dirname -- "$0")/.." && pwd)
T="$REPO/runtime-tests"
WWW="$T/www"
RES="$T/server-results"
SERVER=10.10.3.10
BIG_MB=${BIG_MB:-5}
HUGE_MB=${HUGE_MB:-20}

[[ $EUID -eq 0 ]] || { echo "run with sudo" >&2; exit 1; }

IF_C=$(ip -o -4 addr show | awk -v ip="$SERVER" '{ split($4, a, "/"); if (a[1] == ip) { print $2; exit } }')
[[ -n $IF_C ]] || { echo "no interface has $SERVER: run netcfg/server.sh first" >&2; exit 1; }

# Raw sockets do not reserve ports, so a leftover server would answer too.
if pgrep -f build/http-server > /dev/null; then
  echo "an http-server is already running; stop it first (sudo pkill -f build/http-server):" >&2
  pgrep -af build/http-server >&2
  exit 1
fi

mkdir -p "$WWW/subdir" "$WWW/subdirectory" "$WWW/a-longer-directory" "$WWW/images" "$RES"

# Every run, so that a pulled source change is compiled; make skips what is up to date.
make -C "$REPO" > "$RES/make.log" 2>&1 || { cat "$RES/make.log" >&2; exit 1; }
if [[ -n ${SUDO_USER:-} ]]; then chown -R "$SUDO_USER:" "$REPO/build"; fi

printf '%s\n' '<!doctype html><html><body><h1>runtime tests</h1></body></html>' > "$WWW/index.html"
printf '%s\n' '<!doctype html><html><body><h1>subdir</h1></body></html>' > "$WWW/subdir/index.html"
printf '%s\n' '<!doctype html><html><body><h1>a longer directory</h1></body></html>' > "$WWW/a-longer-directory/index.html"
# Request paths of 15, 16, 17, 24 and 29 characters
echo 'fifteen' > "$WWW/abcdefghij.txt"
echo 'sixteen' > "$WWW/abcdefghijk.txt"
echo 'seventeen' > "$WWW/abcdefghijkl.txt"
echo 'twenty-nine' > "$WWW/subdirectory/longer-name.txt"
head -c 2048 /dev/urandom > "$WWW/images/some-picture.png"
# Random files, kept between runs unless their size changes
for spec in "big.bin $BIG_MB" "huge.bin $HUGE_MB"; do
  read -r name mb <<< "$spec"
  bytes=$((mb * 1024 * 1024))
  if [[ ! -f $WWW/$name || $(stat -c %s "$WWW/$name") -ne $bytes ]]; then
    head -c "$bytes" /dev/urandom > "$WWW/$name"
  fi
done
# big.bin again under a 27-character name, as a test's large file might be called
ln -sfn big.bin "$WWW/a-very-large-file-name.bin"
(cd "$WWW" && md5sum index.html subdir/index.html big.bin huge.bin abcdefghij.txt abcdefghijk.txt \
  abcdefghijkl.txt subdirectory/longer-name.txt a-longer-directory/index.html images/some-picture.png \
  a-very-large-file-name.bin > MD5SUMS)

# The kernel has no socket on these ports and would reset every connection.
RST_RULE=(OUTPUT -p tcp --sport 8080:8082 --tcp-flags RST RST -j DROP)
ADDED_RULE=0
if ! iptables -C "${RST_RULE[@]}" 2> /dev/null; then
  iptables -A "${RST_RULE[@]}"
  ADDED_RULE=1
fi

PIDS=()
cleanup() {
  for pid in "${PIDS[@]}"; do kill "$pid" 2> /dev/null || true; done
  wait 2> /dev/null || true
  if [[ $ADDED_RULE -eq 1 ]]; then iptables -D "${RST_RULE[@]}" || true; fi
  if [[ -n ${SUDO_USER:-} ]]; then chown -R "$SUDO_USER:" "$WWW" "$RES" || true; fi
}
trap cleanup EXIT
trap 'exit 130' INT TERM

for port in 8080 8081 8082; do
  "$REPO/server/run-server" -p "$port" -d "$WWW" --log "$RES/srv-$port.log" 2> "$RES/srv-$port.err" &
  PIDS+=($!)
done
tcpdump -i any -nn -s 128 -U -Z root -w "$RES/srv-8082.pcap" 'tcp port 8082' 2> "$RES/tcpdump.err" &
PIDS+=($!)
python3 -m http.server 8000 --bind "$SERVER" --directory "$WWW" > "$RES/python-8000.log" 2>&1 &
PIDS+=($!)
python3 -m http.server 8009 --bind "$SERVER" --directory "$RES" > /dev/null 2>&1 &
PIDS+=($!)

(
  set +e
  date
  uname -r
  echo "IF_C=$IF_C"
  ip -br addr
  ip route
  ethtool -k "$IF_C" | grep offload
  iptables -S OUTPUT
  tc qdisc show dev "$IF_C"
  sysctl net.ipv4.tcp_congestion_control
  grep -n 'const std::string_view path' "$REPO/src/http/server.cpp"
  ls -l --time-style=full-iso "$REPO/build/http-server"
  cat "$WWW/MD5SUMS"
) > "$RES/server-info.txt" 2>&1

sleep 2
for pid in "${PIDS[@]}"; do
  if ! kill -0 "$pid" 2> /dev/null; then
    echo "something failed to start (is port 8000 or 8009 in use?); see $RES" >&2
    exit 1
  fi
done

echo "Ready: LAN C is $IF_C, test files are in $WWW."
echo "Now run on the client VM: sudo bash runtime-tests/client.sh"
echo "Leave this running until client.sh prints 'all done', then press Ctrl-C here."
wait
