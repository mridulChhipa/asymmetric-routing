#!/bin/bash
# server.sh IF_C
# Host: LAN C 10.10.3.10/24. Does not forward.
# Default route via r2. Replies to the client leave toward r2, which sends them
# over Link D. Reverse-path filtering stays strict: those replies, and the
# requests, both use LAN C.

set -euo pipefail

if [[ $# -ne 1 ]]; then
  echo "usage: $0 IF_C" >&2
  exit 1
fi

IF_C=$1

# A4: the server is a host.
sysctl -w net.ipv4.ip_forward=0

# A7: stay strict.
sysctl -w net.ipv4.conf.all.rp_filter=1
sysctl -w "net.ipv4.conf.${IF_C}.rp_filter=1"

ip addr add 10.10.3.10/24 dev "$IF_C"

ip link set "$IF_C" up

# A3: the server sends the client's traffic to r2, which forwards it over Link D.
ip route add default via 10.10.3.1 dev "$IF_C"
