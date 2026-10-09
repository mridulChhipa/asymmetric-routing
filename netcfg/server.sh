IF_C=$1

sysctl -w net.ipv4.ip_forward=0

ip addr add 10.10.3.10/24 dev $IF_C
ip link set $IF_C up

ip route add default via 10.10.3.1 dev $IF_C
