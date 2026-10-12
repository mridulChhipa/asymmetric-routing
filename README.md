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

Four Ubuntu VMs: **client**, **r1**, **r2**, and **server**. Copy this repository to `~/asymmetric-routing` on each VM. r1 and r2 only need `netcfg/`. The client and the server need the whole tree.

While NAT is still attached, on the client and the server:

```sh
sudo apt update
sudo apt install -y build-essential python3 curl wget tcpdump ethtool iptables
```

r1 and r2 need no extra packages. After the packages are installed, detach NAT. The names below are the internal NICs on these VMs (`eth1`, `eth2`, `eth3`). Run `ip -br link` and substitute the names if they differ.

Run each `netcfg` script once per boot, as root, before any of the downloads.

## Build

On the client and on the server:

```sh
cd ~/asymmetric-routing
make
chmod +x netcfg/*.sh client/run-client server/run-server
```

`make clean` removes `build/`.

## Network

Configure the routers first, then the two hosts. Arguments are the interface names from the handout: `client.sh IF_A IF_D`, `r1.sh IF_A IF_B`, `r2.sh IF_B IF_C IF_D`, `server.sh IF_C`.

On **r1** (`eth1` is LAN A, `eth2` is LAN B):

```sh
cd ~/asymmetric-routing
sudo ./netcfg/r1.sh eth1 eth2
```

On **r2** (`eth1` is LAN B, `eth2` is LAN C, `eth3` is Link D):

```sh
cd ~/asymmetric-routing
sudo ./netcfg/r2.sh eth1 eth2 eth3
```

On the **client** (`eth1` is LAN A, `eth2` is Link D):

```sh
cd ~/asymmetric-routing
sudo ./netcfg/client.sh eth1 eth2
```

On the **server** (`eth1` is LAN C):

```sh
cd ~/asymmetric-routing
sudo ./netcfg/server.sh eth1
```

## Raw sockets

The client and the server send TCP through raw sockets, so the kernel still emits its own RST for those flows. Drop those RSTs before starting either program. Replies from the server arrive on the client’s Link D interface (`eth2`); turn off receive offload there so segments are not merged before the raw socket sees them.

On the **client**:

```sh
sudo iptables -A OUTPUT -p tcp --sport 61000:65535 --tcp-flags RST RST -j DROP
sudo ethtool -K eth2 gro off lro off
```

On the **server**, the `--sport` value is the port passed to `run-server` (`8080` below). This rule does not affect the standard server on port 8000.

```sh
sudo iptables -A OUTPUT -p tcp --sport 8080 --tcp-flags RST RST -j DROP
```

## Files on the server

Create the document root before starting either server. `blob.bin` is 200 KB. Stay in the repository root for these commands; do not `cd www` first.

```sh
cd ~/asymmetric-routing
mkdir -p www
printf '%s\n' '<!doctype html><html><body><h1>assignment 3</h1></body></html>' > www/index.html
dd if=/dev/urandom of=www/blob.bin bs=1024 count=200
md5sum www/index.html www/blob.bin
```

## Download from a standard web server

On the **server**, leave this running in its own terminal. It serves the `www` directory on port 8000. Stop it with Ctrl-C after the checks below.

```sh
cd ~/asymmetric-routing/www
python3 -m http.server 8000 --bind 10.10.3.10
```

On the **client**:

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

Each pair of checksums must match. A complete 2xx response exits `0`. Any other complete response exits `1`. Anything else (invalid URL, DNS failure, connection refused, timeout, incomplete body) exits `2`.

`run-client` takes `URL [-o OUTFILE] [--log LOGFILE]`. The URL form is `http://HOST[:PORT][/PATH]`. The default port is 80 and the default path is `/`.

## Download from this server

Stop the Python server if it is still running, then on the **server** leave this running. It serves `./www` on port 8080, one connection at a time, until killed.

```sh
cd ~/asymmetric-routing
sudo ./server/run-server -p 8080 -d ./www --log server.log
```

`run-server` takes `[-p PORT] [-d DOCROOT] [--log LOGFILE]`. The default port is 8080 and the default document root is `./www`.

On the **client**, terminal 1, start the capture and leave it running. Stop it with Ctrl-C after the three downloads finish.

```sh
sudo tcpdump -nn -i any 'host 10.10.3.10 and tcp'
```

On the **client**, terminal 2, only after `tcpdump` is listening:

```sh
cd ~/asymmetric-routing
sudo ./client/run-client 'http://10.10.3.10:8080/blob.bin' -o ours.bin --log ours.log
echo "ours_exit:$?"
curl -o curl.bin 'http://10.10.3.10:8080/blob.bin'
wget -O wget.bin 'http://10.10.3.10:8080/blob.bin'
md5sum ours.bin curl.bin wget.bin
```

On the **server**, this sum must match the three sums above:

```sh
md5sum ~/asymmetric-routing/www/blob.bin
```

Stop `run-server` with Ctrl-C when finished.
