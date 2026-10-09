IF_B=$1; IF_C=$2; IF_D=$3

sysctl -w net.ipv4.ip_forward=1
sysctl -w net.ipv4.conf.$IF_B.rp_filter=2   # Asymmetric routing

ip addr add 10.10.2.2/24 dev $IF_B
ip addr add 10.10.3.1/24 dev $IF_C
ip addr add 10.10.4.1/30 dev $IF_D

# Bring the down interfaces up
ip link set $IF_B up
ip link set $IF_C up
ip link set $IF_D up

ip route add 10.10.1.10/32 via 10.10.4.2 dev $IF_D   # to client over Link D
ip route add 10.10.1.0/24 via 10.10.2.1 dev $IF_B    # rest of LAN A (r1) via r1
