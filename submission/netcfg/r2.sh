#!/bin/bash
# r2.sh IF_B IF_C IF_D
# Router: LAN B 10.10.2.2/24, LAN C 10.10.3.1/24, Link D 10.10.4.1/30.
# No default route. The client host is reached over Link D; the rest of LAN A
# is reached via r1. Forward traffic from the client arrives on LAN B, so that
# interface uses loose reverse-path filtering.

set -euo pipefail

if [[ $# -ne 3 ]]; then
  echo "usage: $0 IF_B IF_C IF_D" >&2
  exit 1
fi

IF_B=$1
IF_C=$2
IF_D=$3

# A4: r2 forwards.
sysctl -w net.ipv4.ip_forward=1

# A7 allows r2 to leave strict mode. Only LAN B needs it: packets from the
# client arrive there, but the route back to the client leaves on Link D.
sysctl -w net.ipv4.conf.all.rp_filter=1
sysctl -w "net.ipv4.conf.${IF_B}.rp_filter=2"
sysctl -w "net.ipv4.conf.${IF_C}.rp_filter=1"
sysctl -w "net.ipv4.conf.${IF_D}.rp_filter=1"

ip addr add 10.10.2.2/24 dev "$IF_B"
ip addr add 10.10.3.1/24 dev "$IF_C"
ip addr add 10.10.4.1/30 dev "$IF_D"

ip link set "$IF_B" up
ip link set "$IF_C" up
ip link set "$IF_D" up

# A3: packets for the client go out Link D, not back through r1.
ip route add 10.10.1.10/32 via 10.10.4.2 dev "$IF_D"
# A1: every other address on LAN A, including r1, is reached through r1.
ip route add 10.10.1.0/24 via 10.10.2.1 dev "$IF_B"
