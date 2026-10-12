#!/bin/bash
# r1.sh IF_A IF_B
# Router: LAN A 10.10.1.1/24, LAN B 10.10.2.1/24.
# One default route via r2 covers every network r1 is not attached to.
# Reverse-path filtering stays strict: forward traffic arrives on the interface
# that the route back to the sender uses.

set -euo pipefail

if [[ $# -ne 2 ]]; then
  echo "usage: $0 IF_A IF_B" >&2
  exit 1
fi

IF_A=$1
IF_B=$2

# A4: r1 forwards.
sysctl -w net.ipv4.ip_forward=1

# A7: stay strict. Setting all as well keeps the effective value at 1 even when
# the distribution default for "all" is loose (the kernel uses the max).
sysctl -w net.ipv4.conf.all.rp_filter=1
sysctl -w "net.ipv4.conf.${IF_A}.rp_filter=1"
sysctl -w "net.ipv4.conf.${IF_B}.rp_filter=1"

ip addr add 10.10.1.1/24 dev "$IF_A"
ip addr add 10.10.2.1/24 dev "$IF_B"

ip link set "$IF_A" up
ip link set "$IF_B" up

# A5: a single route to every network r1 is not attached to (LAN C and Link D).
ip route add default via 10.10.2.2 dev "$IF_B"
