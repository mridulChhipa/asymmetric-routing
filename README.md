# COL334 Assignment 3 — Asymmetric Routing

## Team

- Mridul Chhipa, 2024CS10411
- Harsh Verma, 2024CS10499

## Language

C++20, compiled with `g++` (`-std=c++20 -Wall -Wextra -O2`). The HTTP client and server use this repository’s TCP stack over raw IPv4 sockets. Build and run on Ubuntu 22.04.

`make` from the repository root produces:

- `build/http-client`, started by `client/run-client`
- `build/http-server`, started by `server/run-server`

## Machines

Four Ubuntu VMs: **client**, **r1**, **r2**, and **server**. Copy this repository to `~/asymmetric-routing` on each VM before removing NAT. r1 and r2 only need `netcfg/`. The client and the server need the whole tree.

While NAT is still attached, on the client and the server:

```sh
sudo apt update
sudo apt install -y build-essential python3 curl wget traceroute tcpdump ethtool
```

r1 and r2 need no packages.

Shut down all four VMs, disable only the NAT adapter on each, and start them again. Internal adapters stay as they are. Run each `netcfg` script once per boot, as root. Interface names below assume the old NAT NIC was `enp0s3` and the internal NICs are `enp0s8`, `enp0s9`, and `enp0s10`. Check `ip -br link` and change `IF_*` if the names differ.

## Build

On the client and on the server:

```sh
cd ~/asymmetric-routing
chmod +x netcfg/*.sh client/run-client server/run-server
make
```

`make clean` removes `build/`.

On the server, create the files the later downloads use. `blob.bin` is 200 KB.

```sh
cd ~/asymmetric-routing
mkdir -p www
printf '%s\n' '<!doctype html><html><body><h1>assignment 3</h1></body></html>' > www/index.html
dd if=/dev/urandom of=www/blob.bin bs=1024 count=200
md5sum www/index.html www/blob.bin
```

## Network configuration

The programs use raw sockets, so the kernel will emit its own TCP RST for these flows. Drop those RSTs, and turn off segmentation offload on the internal NICs, or the transfers fail.

On the client (`enp0s8` is LAN A, `enp0s9` is Link D):

```sh
sudo ethtool -K enp0s8 tso off gso off gro off tx off rx off
sudo ethtool -K enp0s9 tso off gso off gro off tx off rx off
sudo iptables -A OUTPUT -p tcp -d 10.10.3.10 --tcp-flags RST RST -j DROP
```

On the server (`enp0s8` is LAN C). The `--sport` value must be the port passed to `run-server` (`8080` below):

```sh
sudo ethtool -K enp0s8 tso off gso off gro off tx off rx off
sudo iptables -A OUTPUT -p tcp --sport 8080 --tcp-flags RST RST -j DROP
```

### r1

`IF_A` is LAN A, `IF_B` is LAN B.

```sh
cd ~/asymmetric-routing
ip -br link
IF_A=enp0s8
IF_B=enp0s9
sudo ./netcfg/r1.sh "$IF_A" "$IF_B"
ip -br addr
ip route
sysctl net.ipv4.ip_forward
sysctl net.ipv4.conf.all.rp_filter
sysctl "net.ipv4.conf.${IF_A}.rp_filter"
sysctl "net.ipv4.conf.${IF_B}.rp_filter"
```

### r2

`IF_B` is LAN B, `IF_C` is LAN C, `IF_D` is Link D.

```sh
cd ~/asymmetric-routing
ip -br link
IF_B=enp0s8
IF_C=enp0s9
IF_D=enp0s10
sudo ./netcfg/r2.sh "$IF_B" "$IF_C" "$IF_D"
ip -br addr
ip route
sysctl net.ipv4.ip_forward
sysctl net.ipv4.conf.all.rp_filter
sysctl "net.ipv4.conf.${IF_B}.rp_filter"
sysctl "net.ipv4.conf.${IF_C}.rp_filter"
sysctl "net.ipv4.conf.${IF_D}.rp_filter"
```

### client

`IF_A` is LAN A, `IF_D` is Link D.

```sh
cd ~/asymmetric-routing
ip -br link
IF_A=enp0s8
IF_D=enp0s9
sudo ./netcfg/client.sh "$IF_A" "$IF_D"
ip -br addr
ip route
sysctl net.ipv4.ip_forward
sysctl net.ipv4.conf.all.rp_filter
sysctl "net.ipv4.conf.${IF_A}.rp_filter"
sysctl "net.ipv4.conf.${IF_D}.rp_filter"
```

### server

`IF_C` is LAN C.

```sh
cd ~/asymmetric-routing
ip -br link
IF_C=enp0s8
sudo ./netcfg/server.sh "$IF_C"
ip -br addr
ip route
sysctl net.ipv4.ip_forward
sysctl net.ipv4.conf.all.rp_filter
sysctl "net.ipv4.conf.${IF_C}.rp_filter"
```

## Check the path

Client to server should be client, r1, r2, server. Server to client should be server, r2, client.

On the client:

```sh
ping -c 3 10.10.3.10
traceroute -n 10.10.3.10
```

On the server:

```sh
ping -c 3 10.10.1.10
traceroute -n 10.10.1.10
```

## Run against a standard web server

On the server, leave this running:

```sh
cd ~/asymmetric-routing/www
python3 -m http.server 8000 --bind 10.10.3.10
```

On the client:

```sh
cd ~/asymmetric-routing
sudo ./client/run-client 'http://10.10.3.10:8000/index.html' -o html-from-client.html --log client-html.log
echo "html_exit:$?"
sudo ./client/run-client 'http://10.10.3.10:8000/blob.bin' -o bin-from-client.bin --log client-bin.log
echo "bin_exit:$?"
curl -o html-from-curl.html 'http://10.10.3.10:8000/index.html'
curl -o bin-from-curl.bin 'http://10.10.3.10:8000/blob.bin'
md5sum html-from-client.html html-from-curl.html
md5sum bin-from-client.bin bin-from-curl.bin
```

A `2xx` response exits `0`. Any other complete response exits `1`. Anything else exits `2`. Stop the Python server with Ctrl-C when finished.

`run-client` takes `URL [-o OUTFILE] [--log LOGFILE]`. The URL form is `http://HOST[:PORT][/PATH]`. The default port is 80 and the default path is `/`.

## Run against this server

On the server, leave this running:

```sh
cd ~/asymmetric-routing
sudo ./server/run-server -p 8080 -d ./www --log server.log
```

`run-server` takes `[-p PORT] [-d DOCROOT] [--log LOGFILE]`. The default port is 8080 and the default document root is `./www`. It serves one connection at a time until killed.

On the client, terminal 1, leave the capture running and stop it with Ctrl-C after the download:

```sh
sudo tcpdump -nn -i any 'host 10.10.3.10 and tcp'
```

On the client, terminal 2:

```sh
cd ~/asymmetric-routing
sudo ./client/run-client 'http://10.10.3.10:8080/blob.bin' -o ours.bin --log ours.log
echo "ours_exit:$?"
curl -o curl.bin 'http://10.10.3.10:8080/blob.bin'
wget -O wget.bin 'http://10.10.3.10:8080/blob.bin'
md5sum ours.bin curl.bin wget.bin
```

On the server, this sum must match the three sums above:

```sh
md5sum ~/asymmetric-routing/www/blob.bin
```

Stop `run-server` with Ctrl-C when finished.
