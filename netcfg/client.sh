IF_A=$1; IF_D=$2

sysctl -w net.ipv4.ip_forward=0 # Client is host and must not forward packets
sysctl -w net.ipv4.conf.$IF_D.rp_filter=2   # Asymmetric routing

ip addr add 10.10.1.10/24 dev $IF_A
ip addr add 10.10.4.2/30 dev $IF_D

# Bring the down interfaces up
ip link set $IF_A up
ip link set $IF_D up

ip route add default via 10.10.1.1 dev $IF_A
