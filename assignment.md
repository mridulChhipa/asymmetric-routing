# COL334 Assignment 3 — Full Explanation

This assignment has you build a small network of virtual machines, configure its routing by hand, and implement TCP and HTTP yourself on top of raw sockets.

There are five implementation parts (A–E), a written report, and a viva. Client and server programs must always run on different machines. Loopback is not supported.

---

## Overview of the five parts

| Part | What you build | Where it runs |
| --- | --- | --- |
| A | Four Linux VMs, addresses, and static routes | client, r1, r2, server |
| B | Your own TCP/IPv4 stack over raw sockets | used by the client and the server |
| C | HTTP client that downloads one URL | client VM |
| D | HTTP server that serves files from a directory | server VM |
| E | Your client downloads files from your server | client talks to server across the network |

Routers **r1** and **r2** only forward packets. The kernel does that for them. Requirements T1–T14 apply to your client and server programs, not to the routers.

---

## Part A — The Network (10%)

Set up four Linux virtual machines connected by four internal networks. Configure every address and route by hand so that traffic follows the paths and constraints below. Submit one configuration script per machine.

### 1.1 Topology

Four machines: **client**, **r1**, **r2**, **server**.

Four networks:

- **LAN A** — `10.10.1.0/24` — connects client and r1
- **LAN B** — `10.10.2.0/24` — connects r1 and r2
- **LAN C** — `10.10.3.0/24` — connects r2 and server
- **Link D** — `10.10.4.0/30` — a point-to-point link between client and r2

ASCII sketch of Figure 1:

```
client -------- LAN A -------- r1 -------- LAN B -------- r2 -------- LAN C -------- server
  |            10.10.1.0/24              10.10.2.0/24              10.10.3.0/24
  |            .10              .1       .1              .2       .1              .10
  |
  +-------------------------------- Link D 10.10.4.0/30 -------------------------------- r2
                                   .2                                              .1
```

A number such as `.10` next to a machine is the last octet of that machine’s address on that network. For example, `.10` next to the client on LAN A (`10.10.1.0/24`) means `10.10.1.10`.

### 1.2 Addressing plan

Use exactly these addresses (Table 1).

| Machine | Interface on | Address |
| --- | --- | --- |
| client | LAN A | `10.10.1.10/24` |
| client | Link D | `10.10.4.2/30` |
| r1 | LAN A | `10.10.1.1/24` |
| r1 | LAN B | `10.10.2.1/24` |
| r2 | LAN B | `10.10.2.2/24` |
| r2 | LAN C | `10.10.3.1/24` |
| r2 | Link D | `10.10.4.1/30` |
| server | LAN C | `10.10.3.10/24` |

`/30` on Link D means the network has only two usable host addresses: `.1` (r2) and `.2` (client). The network address is `10.10.4.0` and the broadcast is `10.10.4.3`.

### 1.3 Routing requirements

These are the constraints your scripts must satisfy.

**A1. Full reachability.** Every machine can reach every address on LANs A, B, and C. The client and r2 can also reach each other over Link D.

**A2. Forward path.** Packets from the client to the server travel:

```
client → r1 → r2 → server
```

That is LAN A, then LAN B, then LAN C. They do **not** take Link D on the way to the server.

**A3. Return path.** Packets from the server to the client travel:

```
server → r2 → client
```

over Link D. They do **not** go back through r1. The two directions are asymmetric.

**A4. Who forwards.** r1 and r2 are routers. The client and the server are hosts and must not forward packets. Enable IP forwarding on r1 and r2 only. Leave it off on the client and the server.

**A5. r1’s routes.** r1 reaches all networks it is not attached to with a **single** route, and has no other routes besides its directly connected networks.

r1 is attached to LAN A and LAN B. It is not attached to LAN C or Link D. “A single route” for everything it is not attached to means one route that covers both of those (a summary or a default), plus the two connected routes, and nothing else.

**A6. r2 has no default route.** r2 must have specific routes only. It is attached to LAN B, LAN C, and Link D, so it already reaches those directly. It still needs a route to LAN A (the client’s address `10.10.1.10` is on LAN A, and the return path to the client is over Link D, so that route points at Link D / the client).

**A7. Reverse-path filtering.** All machines start with strict reverse-path filtering (`rp_filter = 1`), and it must stay strict on **r1** and the **server**.

On the client and on r2, strict filtering will drop the asymmetric traffic (packets arrive on a different interface than the route back to the source). You will need to relax `rp_filter` on those two machines so A2 and A3 can both work. It must remain `1` on r1 and the server.

**A8. Static configuration only.** No DHCP and no routing daemons.

### Why the paths are asymmetric (needed for the report too)

- Client → server uses r1 as the next hop, so the packet crosses LAN A, r1, LAN B, r2, LAN C.
- Server → client: r2 has a route to the client (LAN A, or specifically `10.10.1.10`) via Link D, so the reply goes server → r2 → client and never visits r1.
- That is why traceroute in the two directions shows different hops, and why r2 shows up with a particular address (the address of the interface the probe arrives on / the source address r2 uses when it replies).

Strict reverse-path filtering checks that the interface a packet arrived on is the interface the kernel would use to send a packet back to that source. With asymmetric routing, that check fails on the client (return packets arrive on Link D, but the route to the server is via LAN A / r1) and on r2 (forward packets from the client arrive on LAN B, but the route back to the client is via Link D). That is why A7 forces `rp_filter = 1` to stay only on r1 and the server.

### 1.4 Network configuration scripts

Submit four bash scripts in `netcfg/`. Interface names are passed as arguments (Table 2). Do not hard-code interface names such as `enp0s3`.

| Script | Usage |
| --- | --- |
| `netcfg/client.sh` | `client.sh IF_A IF_D` |
| `netcfg/r1.sh` | `r1.sh IF_A IF_B` |
| `netcfg/r2.sh` | `r2.sh IF_B IF_C IF_D` |
| `netcfg/server.sh` | `server.sh IF_C` |

Rules for every script:

- Each script runs **once**, as **root**, on a freshly booted machine.
- Interfaces exist but are **down** and have **no addresses**.
- After the script, the machine must meet all requirements A1–A8.
- Use **only** `ip` and `sysctl`.
- Refer to interfaces only through the arguments. Do not touch any other interface.
- The configuration does **not** need to survive a reboot.

Typical things each script must do (derived from the requirements; the assignment does not prescribe the exact commands):

- Bring the given interfaces up.
- Assign the addresses from Table 1.
- Install the routes required by A2, A3, A5, and A6.
- Turn forwarding on for r1 and r2, and leave it off for client and server (A4).
- Set `rp_filter` appropriately (A7): stay at 1 on r1 and the server; relax it where asymmetric routing would otherwise drop packets.

### 1.5 Virtual machines

Build the network with four **Ubuntu** VMs (**22.04 preferred**, or a later release) in **VirtualBox**, or any hypervisor that supports isolated internal networks (VMware Fusion, or UTM on Apple Silicon Macs).

- LANs A, B, C and Link D are **four separate internal networks**.
- Once packages are installed, each VM must be attached **only** to its internal networks.
- A NAT adapter may be used **temporarily** for installing software. Remove it (or detach it) afterwards.
- The internal networks must be isolated: **no DHCP server** and **no connection to the host computer**.

Before running your scripts, set `rp_filter` to **1** on every interface of every VM. Ubuntu’s default is **2** (loose mode). Evaluation starts from strict mode (`rp_filter = 1`), and your scripts are judged from that state.

Which VM attaches to which network:

| VM | Internal networks |
| --- | --- |
| client | LAN A, Link D |
| r1 | LAN A, LAN B |
| r2 | LAN B, LAN C, Link D |
| server | LAN C |

---

## Part B — TCP/IPv4 over Raw Sockets (15%)

Implement TCP over raw sockets. You build every IPv4 and TCP header you send, parse every header you receive, and handle connection setup, reliable data transfer, and teardown yourself.

Your HTTP client and HTTP server both use this implementation.

Requirements **T1–T14** apply to your client and server programs. r1 and r2 only forward packets, which the kernel does for them.

### 2.1 Outgoing packets

**T1. IPv4 header.** Build the complete IPv4 header yourself, including its checksum. The identification field must be **non-zero**.

**T2. TCP header.** Build the complete TCP header yourself, including its checksum (the TCP checksum covers the pseudo-header, the TCP header, and the payload).

**T3. Options and MSS.**

- SYN and SYN-ACK segments carry **exactly one** option: **MSS = 1460**.
- No other options are sent (no window scale, no SACK, no timestamps).
- Data segments carry at most `min(1460, peer’s MSS)` bytes of payload.

### 2.2 Incoming packets

**T4. Checksums and options.** Verify the checksums of every received packet and **silently drop** invalid ones. Handle TCP options: use the peer’s MSS and **ignore** the others.

**T5. Demultiplexing.** Process only packets that belong to your connection (matching addresses and ports).

### 2.3 Connection management

**T6. ISN.** Choose a random initial sequence number.

**T7. Three-way handshake.**

- An unanswered SYN or SYN-ACK is retransmitted after **at most 1 second**.
- The handshake keeps trying for **at least 6 seconds** before giving up.

**T8. RST.** Abort the connection immediately when a RST arrives for it.

**T9. Teardown.**

- Acknowledge the peer’s FIN.
- After sending your own FIN, retransmit it until it is acknowledged, and wait for the peer’s FIN.
- Give up after **at most 2 seconds**.
- **TIME_WAIT is not required.**

### 2.4 Reliable data transfer

**T10. Sending.**

- Never have more unacknowledged data than **both** your congestion window (T14) **and** the peer’s advertised window allow.
- Handle cumulative ACKs.
- Retransmit lost data. Retransmission timeout is **at most 1 second**.
- Give up if nothing is acknowledged for **10 seconds**.

**T11. Receiving.**

- Deliver bytes to HTTP **in order** and **exactly once**.
- Send a **cumulative ACK** for every data segment received, including duplicate and out-of-order ones.
- Advertise a **fixed window of 65535**.

**T12. Loss and reordering.** Transfers must complete correctly under packet loss and reordering. Out-of-order segments that fall inside your window must be **kept**, not discarded.

**T13. Ports.**

- The client uses a random source port in **61000–65535**.
- The server listens on the port given by `-p`.

### 2.5 Congestion control

**T14.** Implement congestion control in the style of standard TCP (for example **Reno**):

- The sending rate must **grow** while the network has spare capacity.
- The sending rate must **back off** when packets are lost.

Fairness test: when your client downloads from your server while other TCP connections share the same bottleneck (for example `curl` downloading from a standard web server), the connections should share the link **roughly equally**. This must also hold with **several connections of each kind at the same time**.

A Reno-style controller typically:

- Starts with a small congestion window and grows it (slow start, then congestion avoidance).
- Cuts the window when loss is detected (timeout and/or duplicate ACKs).
- Never sends more than the minimum of the congestion window and the peer’s advertised window (T10).

### 2.6 Packet log

With `--log FILE`, **both** programs write one line per TCP segment they **send** (including retransmissions and pure ACKs) or **receive and accept** (belongs to the connection and passes both checksums).

Exact format, single spaces:

```
DIR SRC_IP:SPORT > DST_IP:DPORT ttl=T id=I seq=S ack=A flags=0xFF win=W len=L mss=M
```

| Field | Meaning |
| --- | --- |
| `DIR` | `SEND` or `RECV` |
| `ttl`, `id` | IPv4 TTL and identification, in decimal |
| `seq`, `ack` | Raw 32-bit sequence and acknowledgment fields, unsigned decimal. Not relative. Print `ack` even when the ACK flag is off. |
| `flags` | Byte 13 of the TCP header as `0x` and two lowercase hex digits. Examples: SYN `0x02`, SYN-ACK `0x12`, ACK `0x10` |
| `win` | Raw 16-bit window field, in decimal |
| `len` | TCP payload length in bytes |
| `mss` | MSS option value if present, otherwise `-` |

Example (client side of a handshake; the numbers are illustrative; real sequence numbers are random 32-bit values):

```
SEND 10.10.1.10:62425 > 10.10.3.10:8000 ttl=64 id=301 seq=1000 ack=0 flags=0x02 win=65535 len=0 mss=1460
RECV 10.10.3.10:8000 > 10.10.1.10:62425 ttl=62 id=0 seq=5000 ack=1001 flags=0x12 win=64240 len=0 mss=1460
SEND 10.10.1.10:62425 > 10.10.3.10:8000 ttl=64 id=302 seq=1001 ack=5001 flags=0x10 win=65535 len=0 mss=-
```

- `SEND` lines contain the values **you put into** the packet.
- `RECV` lines contain the values **you parsed**.
- **Flush the log after every line.**

Common flag byte values you will log (byte 13):

| Flags | Hex |
| --- | --- |
| FIN | `0x01` |
| SYN | `0x02` |
| RST | `0x04` |
| PSH | `0x08` |
| ACK | `0x10` |
| SYN-ACK | `0x12` |
| FIN-ACK | `0x11` |
| PSH-ACK | `0x18` |

### 2.7 Not required

You do **not** have to implement:

- Window scaling
- SACK
- Timestamps
- TIME_WAIT
- Urgent data
- IP options
- Fragmentation
- IPv6
- Zero-window probing
- More than one connection at a time
- HTTP keep-alive
- HTTPS
- Redirects
- Compression
- Request bodies

---

## Part C — HTTP Client (15%)

Write an HTTP client that uses **your** TCP to download **one** URL from a standard web server and save the response body.

```
sudo ./client/run-client URL [-o OUTFILE] [--log LOGFILE]
```

### URL

Form: `http://HOST[:PORT][/PATH]`

- `HOST` is an IPv4 address or a host name.
- Default port is **80**.
- Default path is **`/`**.
- `PATH` may include a query string, for example `/search?q=tcp`.

### Request

Exactly **one** HTTP/1.1 GET per run.

- The request target is `PATH` exactly as it appears in the URL, including any query string.
- The `Host` header is exactly as written in the URL.
- The request includes `Connection: close`.
- The request does **not** include `Accept-Encoding`.

### Response framing

Support all three of these. Header names are **case-insensitive**.

1. `Content-Length`
2. `Transfer-Encoding: chunked` — ignore chunk extensions and trailers
3. Bodies that end when the server closes the connection

### Output

- Write **only the body** to `OUTFILE`, or to **stdout** if `-o` is not given.
- Print the **status line** to **stderr**.

### Exit codes

| Code | When |
| --- | --- |
| `0` | A complete response with a **2xx** status |
| `1` | A complete response with any other status. Still save the body. Do **not** follow redirects. |
| `2` | Anything else: invalid URL, DNS failure, connection refused, timeout, incomplete body |

### Connection close

Close the connection (requirement T9) once the response is complete.

---

## Part D — HTTP Server (15%)

Write an HTTP server that uses **your** TCP to serve files from a directory to standard clients such as `curl` and `wget`.

```
sudo ./server/run-server [-p PORT] [-d DOCROOT] [--log LOGFILE]
```

Defaults:

- `-p 8080`
- `-d ./www`

### Lifetime and connections

- The server runs until it is killed.
- It handles **one connection at a time**.
- It **never exits** because of a misbehaving client.
- It accepts connections on `PORT` for **any** of the machine’s addresses.
- It replies from the **address the SYN was sent to**.

### Per connection

For each connection it reads the request head, sends **one** response, and closes the connection (T9).

If the request head is not complete within **10 seconds**, it closes the connection **without a response**.

### Choosing the status (Table 4)

Check these conditions **in this order**. The first match wins.

| # | Condition | Status |
| --- | --- | --- |
| 1 | The request line is not `METHOD SP TARGET SP HTTP/x.y`, or `TARGET` does not start with `/` | `400 Bad Request` |
| 2 | `METHOD` is neither `GET` nor `HEAD` | `501 Not Implemented` |
| 3 | A path segment of `TARGET` is `..` | `403 Forbidden` |
| 4 | The file does not exist | `404 Not Found` |
| 5 | Otherwise | `200 OK` |

### Path mapping

- Ignore any query string (everything from `?` onwards).
- Append the remaining path to `DOCROOT`.
- A path ending in `/`, or naming a directory, maps to `index.html` inside it.
- Percent-decoding is **not** required.

### Response format

- Every response, including errors, is **HTTP/1.1**.
- Every response has correct `Content-Length`, `Content-Type`, and `Connection: close`.
- Error responses carry a **small HTML body**.
- A `HEAD` response has the **same headers** as `GET` would, and **no body**.

### Content-Type by extension (Table 5)

Extensions are matched **case-insensitively**.

| Extension | Content-Type | Extension | Content-Type |
| --- | --- | --- | --- |
| `.html`, `.htm` | `text/html` | `.png` | `image/png` |
| `.txt` | `text/plain` | `.jpg`, `.jpeg` | `image/jpeg` |
| `.css` | `text/css` | `.gif` | `image/gif` |
| `.js` | `application/javascript` | `.pdf` | `application/pdf` |
| `.json` | `application/json` | anything else | `application/octet-stream` |

---

## Part E — Client–Server Interoperation (15%)

Your client on the **client** machine must download files from your server on the **server** machine.

Client and server must always run on **different machines**. Loopback is not supported.

This is the end-to-end check that Part A’s routing, Part B’s TCP, Part C’s client, and Part D’s server all work together across the asymmetric path (client → r1 → r2 → server, and the reply server → r2 → client over Link D).

---

## Implementation requirements

### 6.1 Language

C, C++, or Python, using **only the standard libraries**.

- Must build and run on **Ubuntu 22.04** (x86-64, **gcc 11**, **Python 3.10**) **without Internet access**.
- If you develop on a later release, do not use newer language features.

### 6.2 Raw sockets

Programs must send and receive **all TCP traffic** through **raw IP sockets**, and must supply the **complete IPv4 header** of every packet they send.

- The socket must **not** add an IP header for you.
- That means `IP_HDRINCL` must be set.
- Letting the kernel build the IP header (a raw socket **without** `IP_HDRINCL`) results in **zero marks for Part B**.

Raw sockets need root, which is why the launchers are invoked with `sudo`.

### 6.3 Not allowed

Using anything in this list results in **zero marks for Parts B–E**:

- Kernel TCP: `SOCK_STREAM` sockets, `connect()` on a TCP socket, `listen()`, `accept()`.
- `AF_PACKET` sockets.
- Packet or HTTP libraries, for example: `scapy`, `dpkt`, `libpcap`, `libnet`, `http.client`, `http.server`, `urllib`, `requests`, `socketserver`, `asyncio`, `libcurl`.
- Running other programs: `system()`, `popen()`, `subprocess`, `exec*()`. Exception: the launchers may use `exec`.

Debugging tools (Wireshark, tcpdump, scapy, and similar) may be used **outside** your submitted code.

### 6.4 Launchers

- `client/run-client` starts your HTTP client.
- `server/run-server` starts your HTTP server.

They must:

- Be executable.
- Use `exec`.
- Pass on all arguments.
- Work from any working directory.

Example for a Python client:

```sh
#!/bin/sh
exec python3 "$(dirname "$0")/../src/myclient.py" "$@"
```

---

## Submission

### 7.1 ZIP file

Submit **one ZIP** on Gradescope.

Name it with the entry numbers of **both** team members, sorted alphabetically, exactly as they appear on the LMS, in capitals, without spaces or hyphens:

```
A3_<entry_number1>_<entry_number2>.zip
```

Only one team member uploads it to Gradescope and adds the other as a group member.

### Required structure

Everything except the Makefile is mandatory.

```
A3_<entry_number1>_<entry_number2>.zip/
├── netcfg/
│   ├── client.sh
│   ├── r1.sh
│   ├── r2.sh
│   └── server.sh
├── client/
│   └── run-client
├── server/
│   └── run-server
├── src/
│   └── <your source code>
├── Makefile          (optional)
├── README.md
└── report.pdf
```

If a Makefile is present, `make` is run in the top-level directory (**as root**, **without Internet access**) before your programs are used.

Do **not** include binaries, captures, or VM images.

### README.md

The README must state:

- The team members
- The language and compiler or runtime
- How to build

---

## Report (`report.pdf`)

Every screenshot must:

- Be taken on your **four VMs** (not in a simulated network such as a Mininet or container lab)
- Be readable
- Show the **command** that produced it

**R1.** The network-adapter settings of all four VMs, and `ip -br addr` and `ip route` on each.

**R2.** `traceroute -n` from client to server and from server to client, with an explanation of every hop: why the two directions differ, and why r2 appears with the address it does.

**R3.** The reverse-path filtering setting you chose on each machine, and why.

**R4.** Your client downloading an HTML page and a binary file of **at least 100 KB** from a **standard** web server on the server VM (for example `python3 -m http.server`), with the exit codes. The `md5sum` of each file must match that of the same URL fetched with `curl`.

**R5.** `curl`, `wget`, and your client downloading the same file from **your** server. All three `md5sum`s must match the original.

**R6.** A Wireshark or `tcpdump -nn` capture of one complete connection of your client, and a short description of your retransmission, out-of-order buffering, and congestion control.

---

## Grading (Table 6)

| Component | Weight |
| --- | --- |
| Implementation (Parts A–E) | 70% |
| Part A: The Network | 10% |
| Part B: TCP/IPv4 over Raw Sockets | 15% |
| Part C: HTTP Client | 15% |
| Part D: HTTP Server | 15% |
| Part E: Client–Server Interoperation | 15% |
| Report | 10% |
| Viva | 20% |
| **Total** | **100%** |

Hard zeros called out in the assignment:

- Raw socket without `IP_HDRINCL` (kernel builds the IP header) → **zero for Part B**.
- Using anything in the “not allowed” list (kernel TCP, `AF_PACKET`, banned libraries, spawning programs) → **zero for Parts B–E**.

---

## Academic integrity

Submissions are checked for plagiarism against each other and against public TCP implementations.

- Discussing concepts is fine.
- Sharing code is not.
- Directly copy-pasting code from AI tools or LLMs is prohibited.

---

## How the pieces fit together

1. **Part A** builds the path. Forward traffic goes client → r1 → r2 → server. Return traffic goes server → r2 → client over Link D. Scripts in `netcfg/` assign Table 1’s addresses and the routes that create this asymmetry, using only `ip` and `sysctl`.
2. **Part B** is the transport. Client and server open raw IP sockets with `IP_HDRINCL`, build IPv4 and TCP headers, checksum them, handshake, transfer data reliably, run congestion control, and tear the connection down.
3. **Part C** speaks HTTP/1.1 GET on top of that TCP stack and saves one response body.
4. **Part D** accepts one TCP connection at a time on your stack and maps GET/HEAD onto files under the document root.
5. **Part E** is the proof that your client on the client VM can fetch files from your server on the server VM, and that standard tools (`curl`, `wget`, `python3 -m http.server`) can talk to your programs.
6. The **report** documents the VM adapters, routes, traceroutes, `rp_filter` choices, checksum-matching downloads, and a packet capture plus a description of retransmission, reordering, and congestion control.
