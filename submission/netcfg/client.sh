#!/bin/bash
# client.sh IF_A IF_D
# Host: LAN A 10.10.1.10/24, Link D 10.10.4.2/30. Does not forward.
# Traffic to the server uses the default route via r1 (client -> r1 -> r2 -> server).
# Return traffic arrives on Link D, so that interface uses loose reverse-path filtering.

set -euo pipefail

if [[ $# -ne 2 ]]; then
  echo "usage: $0 IF_A IF_D" >&2
  exit 1
fi

IF_A=$1
IF_D=$2

# A4: the client is a host.
sysctl -w net.ipv4.ip_forward=0

# The kernel takes max(conf.all, conf.IF). Pin all to strict, then loosen only
# Link D, where packets from the server arrive (A3) while the route back to the
# server leaves on LAN A (A2).
sysctl -w net.ipv4.conf.all.rp_filter=1
sysctl -w "net.ipv4.conf.${IF_A}.rp_filter=1"
sysctl -w "net.ipv4.conf.${IF_D}.rp_filter=2"

ip addr add 10.10.1.10/24 dev "$IF_A"
ip addr add 10.10.4.2/30 dev "$IF_D"

ip link set "$IF_A" up
ip link set "$IF_D" up

# A2: everything that is not on LAN A or Link D, including the server, goes to r1.
ip route add default via 10.10.1.1 dev "$IF_A"
