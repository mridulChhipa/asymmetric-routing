IF_A=$1; IF_B=$2

sysctl -w net.ipv4.ip_forward=1

ip addr add 10.10.1.1/24 dev $IF_A
ip addr add 10.10.2.1/24 dev $IF_B

# Bring the down interfaces up
ip link set $IF_A up
ip link set $IF_B up

ip route add default via 10.10.2.2 dev $IF_B
