This file contains the various commands or steps done throughout part-A (setup)

- Create virtual switches for the links and lans (all private)




Microsoft Windows [Version 10.0.26300.9457]
(c) Microsoft Corporation. All rights reserved.

C:\Users\mridu>ssh mridul_client@client.mshome.net
mridul_client@client.mshome.net's password:
Welcome to Ubuntu 26.04.1 LTS (GNU/Linux 7.0.0-38-generic x86_64)

 * Documentation:  https://docs.ubuntu.com
 * Management:     https://landscape.canonical.com
 * Support:        https://ubuntu.com/pro

 System information as of Mon Oct 12 03:06:23 PM UTC 2026

  System load:  0.04              Processes:             104
  Usage of /:   74.2% of 9.23GB   Users logged in:       0
  Memory usage: 24%               IPv4 address for eth1: 10.10.1.10
  Swap usage:   4%

 * Canonical Workshop gives developers fast, composable, reproducible, and
   secure developer environments that are perfect for agentic workflows.

   https://ubuntu.com/workshop

1 device has a firmware upgrade available.
Run `fwupdmgr get-upgrades` for more information.


Expanded Security Maintenance for Applications is not enabled.

21 updates can be applied immediately.
To see these additional updates run: apt list --upgradable

Enable ESM Apps to receive additional future security updates.
See https://ubuntu.com/esm or run: sudo pro status

Failed to connect to https://changelogs.ubuntu.com/meta-release-lts. Check your Internet connection or proxy settings



1 device has a firmware upgrade available.
Run `fwupdmgr get-upgrades` for more information.

Last login: Mon Oct 12 09:16:12 2026 from 172.18.64.1
mridul_client@client:~$ sudo ip route del default via 10.10.1.1 dev eth1
[sudo: authenticate] Password:
mridul_client@client:~$ git pull origin main
fatal: not a git repository (or any of the parent directories): .git
mridul_client@client:~$ cd asymmetric-routing/
mridul_client@client:~/asymmetric-routing$ git pull
Username for 'https://github.com': ^[^[^H^H^C
mridul_client@client:~/asymmetric-routing$ ^C
mridul_client@client:~/asymmetric-routing$ sudo ip route add default via 10.
10.1.1 dev eth1
mridul_client@client:~/asymmetric-routing$ make clean
rm -rf build
mridul_client@client:~/asymmetric-routing$ make && chmod +x netcfg/*.sh client/run-client server/run-server
mkdir -p build
g++ -std=c++20 -Wall -Wextra -O2 -o build/http-client src/http/client.cpp src/tcp/ipv4_header.cpp src/tcp/tcp.cpp
mkdir -p build
g++ -std=c++20 -Wall -Wextra -O2 -o build/http-server src/http/server.cpp src/tcp/ipv4_header.cpp src/tcp/tcp.cpp
mridul_client@client:~/asymmetric-routing$ sudo ./client/run-client 'http://10.10.3.10:8000/index.html' -o html-from-client.html --log client-html.log; echo "html_exit:$?"
HTTP/1.0 200 OK
html_exit:0
mridul_client@client:~/asymmetric-routing$ sudo ./client/run-client 'http://10.10.3.10:8000/blob.bin' -o bin-from-client.bin --log client-bin.log; echo "bin_exit:$?"
HTTP/1.0 200 OK
bin_exit:0
mridul_client@client:~/asymmetric-routing$ curl -o html-from-curl.html 'http://10.10.3.10:8000/index.html'
  % Total    % Received % Xferd  Average Speed  Time    Time    Time   Current
                                 Dload  Upload  Total   Spent   Left   Speed
  0      0   0      0   0      0      0      0                              100     63 100     63   0      0  35215      0                              100     63 100     63   0      0  30973      0                              100     63 100     63   0      0  26582      0                              0
mridul_client@client:~/asymmetric-routing$ curl -o bin-from-curl.bin 'http://10.10.3.10:8000/blob.bin'
  % Total    % Received % Xferd  Average Speed  Time    Time    Time   Current
                                 Dload  Upload  Total   Spent   Left   Speed
  0      0   0      0   0      0      0      0                              100 200.0k 100 200.0k   0      0 31.27M      0                              100 200.0k 100 200.0k   0      0 27.88M      0                              100 200.0k 100 200.0k   0      0 26.39M      0                              0
mridul_client@client:~/asymmetric-routing$ md5sum html-from-client.html html-from-curl.html
5c647b618de6f497e249bcfa5d9d4362  html-from-client.html
5c647b618de6f497e249bcfa5d9d4362  html-from-curl.html
mridul_client@client:~/asymmetric-routing$ md5sum bin-from-client.bin bin-from-curl.bin
5c948559135efe61ea0678ddae5880c3  bin-from-client.bin
5c948559135efe61ea0678ddae5880c3  bin-from-curl.bin
mridul_client@client:~/asymmetric-routing$ sudo tcpdump -nn -i any 'host 10.10.3.10 and tcp'
tcpdump: WARNING: any: That device doesn't support promiscuous mode
(Promiscuous mode not supported on the "any" device)
tcpdump: verbose output suppressed, use -v[v]... for full protocol decode
listening on any, link-type LINUX_SLL2 (Linux cooked v2), snapshot length 262144 bytes
15:18:45.729238 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [S], seq 938473724, win 65535, options [mss 1460], length 0
15:18:45.730033 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [S.], seq 1070579300, ack 938473725, win 65535, options [mss 1460], length 0
15:18:45.730064 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 1, win 65535, length 0
15:18:45.730069 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], seq 1:69, ack 1, win 65535, length 68: HTTP: GET /blob.bin HTTP/1.1
15:18:45.730509 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], ack 69, win 65535, length 0
15:18:45.730996 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 1:1461, ack 69, win 65535, length 1460: HTTP: HTTP/1.1 200 OK
15:18:45.731019 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 1461, win 65535, length 0
15:18:45.731357 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 1461:2921, ack 69, win 65535, length 1460: HTTP
15:18:45.731357 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 2921:4381, ack 69, win 65535, length 1460: HTTP
15:18:45.731391 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 2921, win 65535, length 0
15:18:45.731404 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 4381, win 65535, length 0
15:18:45.731834 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 4381:5841, ack 69, win 65535, length 1460: HTTP
15:18:45.731834 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 5841:7301, ack 69, win 65535, length 1460: HTTP
15:18:45.731834 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 7301:8761, ack 69, win 65535, length 1460: HTTP
15:18:45.731834 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 8761:10221, ack 69, win 65535, length 1460: HTTP
15:18:45.731868 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 5841, win 65535, length 0
15:18:45.731876 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 7301, win 65535, length 0
15:18:45.731885 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 8761, win 65535, length 0
15:18:45.731889 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 10221, win 65535, length 0
15:18:45.732232 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 10221:11681, ack 69, win 65535, length 1460: HTTP
15:18:45.732232 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 11681:13141, ack 69, win 65535, length 1460: HTTP
15:18:45.732232 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 13141:14601, ack 69, win 65535, length 1460: HTTP
15:18:45.732232 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 14601:16061, ack 69, win 65535, length 1460: HTTP
15:18:45.732232 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 16061:17521, ack 69, win 65535, length 1460: HTTP
15:18:45.732232 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 17521:18981, ack 69, win 65535, length 1460: HTTP
15:18:45.732232 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 18981:20441, ack 69, win 65535, length 1460: HTTP
15:18:45.732232 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 20441:21901, ack 69, win 65535, length 1460: HTTP
15:18:45.732275 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 11681, win 65535, length 0
15:18:45.732281 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 13141, win 65535, length 0
15:18:45.732294 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 14601, win 65535, length 0
15:18:45.732297 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 16061, win 65535, length 0
15:18:45.732301 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 17521, win 65535, length 0
15:18:45.732305 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 18981, win 65535, length 0
15:18:45.732309 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 20441, win 65535, length 0
15:18:45.732313 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 21901, win 65535, length 0
15:18:45.732710 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 21901:23361, ack 69, win 65535, length 1460: HTTP
15:18:45.732710 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 23361:24821, ack 69, win 65535, length 1460: HTTP
15:18:45.732710 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 24821:26281, ack 69, win 65535, length 1460: HTTP
15:18:45.732710 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 26281:27741, ack 69, win 65535, length 1460: HTTP
15:18:45.732710 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 27741:29201, ack 69, win 65535, length 1460: HTTP
15:18:45.732710 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 29201:30661, ack 69, win 65535, length 1460: HTTP
15:18:45.732710 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 30661:32121, ack 69, win 65535, length 1460: HTTP
15:18:45.732710 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 32121:33581, ack 69, win 65535, length 1460: HTTP
15:18:45.732731 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 33581:35041, ack 69, win 65535, length 1460: HTTP
15:18:45.732731 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 35041:36501, ack 69, win 65535, length 1460: HTTP
15:18:45.732731 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 36501:37961, ack 69, win 65535, length 1460: HTTP
15:18:45.732731 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 37961:39421, ack 69, win 65535, length 1460: HTTP
15:18:45.732731 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 39421:40881, ack 69, win 65535, length 1460: HTTP
15:18:45.732731 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 40881:42341, ack 69, win 65535, length 1460: HTTP
15:18:45.732731 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 42341:43801, ack 69, win 65535, length 1460: HTTP
15:18:45.732731 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 43801:45261, ack 69, win 65535, length 1460: HTTP
15:18:45.732764 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 23361, win 65535, length 0
15:18:45.732771 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 24821, win 65535, length 0
15:18:45.732790 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 26281, win 65535, length 0
15:18:45.732795 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 27741, win 65535, length 0
15:18:45.732798 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 29201, win 65535, length 0
15:18:45.732801 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 30661, win 65535, length 0
15:18:45.732806 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 32121, win 65535, length 0
15:18:45.732810 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 33581, win 65535, length 0
15:18:45.732813 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 35041, win 65535, length 0
15:18:45.732820 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 36501, win 65535, length 0
15:18:45.732823 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 37961, win 65535, length 0
15:18:45.732827 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 39421, win 65535, length 0
15:18:45.732831 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 40881, win 65535, length 0
15:18:45.732835 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 42341, win 65535, length 0
15:18:45.732841 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 43801, win 65535, length 0
15:18:45.732844 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 45261, win 65535, length 0
15:18:45.733215 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 45261:46721, ack 69, win 65535, length 1460: HTTP
15:18:45.733215 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 46721:48181, ack 69, win 65535, length 1460: HTTP
15:18:45.733215 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 48181:49641, ack 69, win 65535, length 1460: HTTP
15:18:45.733215 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 49641:51101, ack 69, win 65535, length 1460: HTTP
15:18:45.733215 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 51101:52561, ack 69, win 65535, length 1460: HTTP
15:18:45.733215 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 52561:54021, ack 69, win 65535, length 1460: HTTP
15:18:45.733215 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 54021:55481, ack 69, win 65535, length 1460: HTTP
15:18:45.733215 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 55481:56941, ack 69, win 65535, length 1460: HTTP
15:18:45.733242 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 56941:58401, ack 69, win 65535, length 1460: HTTP
15:18:45.733242 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 58401:59861, ack 69, win 65535, length 1460: HTTP
15:18:45.733242 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 59861:61321, ack 69, win 65535, length 1460: HTTP
15:18:45.733242 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 61321:62781, ack 69, win 65535, length 1460: HTTP
15:18:45.733242 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 62781:64241, ack 69, win 65535, length 1460: HTTP
15:18:45.733242 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 64241:65701, ack 69, win 65535, length 1460: HTTP
15:18:45.733242 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 65701:67161, ack 69, win 65535, length 1460: HTTP
15:18:45.733242 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 67161:68621, ack 69, win 65535, length 1460: HTTP
15:18:45.733252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 68621:70081, ack 69, win 65535, length 1460: HTTP
15:18:45.733252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 70081:71541, ack 69, win 65535, length 1460: HTTP
15:18:45.733268 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 46721, win 65535, length 0
15:18:45.733274 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 48181, win 65535, length 0
15:18:45.733308 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 49641, win 65535, length 0
15:18:45.733313 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 51101, win 65535, length 0
15:18:45.733316 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 52561, win 65535, length 0
15:18:45.733320 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 54021, win 65535, length 0
15:18:45.733324 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 55481, win 65535, length 0
15:18:45.733328 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 56941, win 65535, length 0
15:18:45.733331 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 58401, win 65535, length 0
15:18:45.733336 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 59861, win 65535, length 0
15:18:45.733339 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 61321, win 65535, length 0
15:18:45.733344 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 62781, win 65535, length 0
15:18:45.733347 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 64241, win 65535, length 0
15:18:45.733351 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 65701, win 65535, length 0
15:18:45.733355 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 67161, win 65535, length 0
15:18:45.733359 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 68621, win 65535, length 0
15:18:45.733362 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 70081, win 65535, length 0
15:18:45.733366 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 71541, win 65535, length 0
15:18:45.733714 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 71541:73001, ack 69, win 65535, length 1460: HTTP
15:18:45.733714 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 73001:74461, ack 69, win 65535, length 1460: HTTP
15:18:45.733714 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 74461:75921, ack 69, win 65535, length 1460: HTTP
15:18:45.733714 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 75921:77381, ack 69, win 65535, length 1460: HTTP
15:18:45.733714 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 77381:78841, ack 69, win 65535, length 1460: HTTP
15:18:45.733714 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 78841:80301, ack 69, win 65535, length 1460: HTTP
15:18:45.733714 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 80301:81761, ack 69, win 65535, length 1460: HTTP
15:18:45.733714 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 81761:83221, ack 69, win 65535, length 1460: HTTP
15:18:45.733733 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 83221:84681, ack 69, win 65535, length 1460: HTTP
15:18:45.733733 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 84681:86141, ack 69, win 65535, length 1460: HTTP
15:18:45.733733 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 86141:87601, ack 69, win 65535, length 1460: HTTP
15:18:45.733733 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 87601:89061, ack 69, win 65535, length 1460: HTTP
15:18:45.733733 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 89061:90521, ack 69, win 65535, length 1460: HTTP
15:18:45.733733 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 90521:91981, ack 69, win 65535, length 1460: HTTP
15:18:45.733797 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 73001, win 65535, length 0
15:18:45.733810 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 74461, win 65535, length 0
15:18:45.733816 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 75921, win 65535, length 0
15:18:45.733820 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 77381, win 65535, length 0
15:18:45.733823 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 78841, win 65535, length 0
15:18:45.733828 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 80301, win 65535, length 0
15:18:45.733832 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 81761, win 65535, length 0
15:18:45.733837 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 83221, win 65535, length 0
15:18:45.733840 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 84681, win 65535, length 0
15:18:45.733844 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 86141, win 65535, length 0
15:18:45.733850 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 87601, win 65535, length 0
15:18:45.733853 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 89061, win 65535, length 0
15:18:45.733857 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 90521, win 65535, length 0
15:18:45.733860 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 91981, win 65535, length 0
15:18:45.734067 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 91981:93441, ack 69, win 65535, length 1460: HTTP
15:18:45.734067 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 93441:94901, ack 69, win 65535, length 1460: HTTP
15:18:45.734067 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 94901:96361, ack 69, win 65535, length 1460: HTTP
15:18:45.734067 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 96361:97821, ack 69, win 65535, length 1460: HTTP
15:18:45.734067 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 97821:99281, ack 69, win 65535, length 1460: HTTP
15:18:45.734067 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 99281:100741, ack 69, win 65535, length 1460: HTTP
15:18:45.734067 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 100741:102201, ack 69, win 65535, length 1460: HTTP
15:18:45.734067 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 102201:103661, ack 69, win 65535, length 1460: HTTP
15:18:45.734086 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 103661:105121, ack 69, win 65535, length 1460: HTTP
15:18:45.734086 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 105121:106581, ack 69, win 65535, length 1460: HTTP
15:18:45.734086 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 106581:108041, ack 69, win 65535, length 1460: HTTP
15:18:45.734086 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 108041:109501, ack 69, win 65535, length 1460: HTTP
15:18:45.734086 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 109501:110961, ack 69, win 65535, length 1460: HTTP
15:18:45.734086 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 110961:112421, ack 69, win 65535, length 1460: HTTP
15:18:45.734086 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 112421:113881, ack 69, win 65535, length 1460: HTTP
15:18:45.734086 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 113881:115341, ack 69, win 65535, length 1460: HTTP
15:18:45.734096 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 115341:116801, ack 69, win 65535, length 1460: HTTP
15:18:45.734096 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 116801:118261, ack 69, win 65535, length 1460: HTTP
15:18:45.734097 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 118261:119721, ack 69, win 65535, length 1460: HTTP
15:18:45.734097 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 119721:121181, ack 69, win 65535, length 1460: HTTP
15:18:45.734097 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 121181:122641, ack 69, win 65535, length 1460: HTTP
15:18:45.734097 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 122641:124101, ack 69, win 65535, length 1460: HTTP
15:18:45.734117 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 93441, win 65535, length 0
15:18:45.734123 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 94901, win 65535, length 0
15:18:45.734141 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 124101:125561, ack 69, win 65535, length 1460: HTTP
15:18:45.734142 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 125561:127021, ack 69, win 65535, length 1460: HTTP
15:18:45.734142 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 127021:128481, ack 69, win 65535, length 1460: HTTP
15:18:45.734142 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 128481:129776, ack 69, win 65535, length 1295: HTTP
15:18:45.734142 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 129776:131236, ack 69, win 65535, length 1460: HTTP
15:18:45.734142 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 131236:132696, ack 69, win 65535, length 1460: HTTP
15:18:45.734142 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 132696:134156, ack 69, win 65535, length 1460: HTTP
15:18:45.734142 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 134156:135616, ack 69, win 65535, length 1460: HTTP
15:18:45.734153 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 135616:137076, ack 69, win 65535, length 1460: HTTP
15:18:45.734216 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 96361, win 65535, length 0
15:18:45.734220 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 97821, win 65535, length 0
15:18:45.734223 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 99281, win 65535, length 0
15:18:45.734231 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 100741, win 65535, length 0
15:18:45.734234 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 102201, win 65535, length 0
15:18:45.734238 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 103661, win 65535, length 0
15:18:45.734245 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 105121, win 65535, length 0
15:18:45.734249 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 106581, win 65535, length 0
15:18:45.734253 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 108041, win 65535, length 0
15:18:45.734257 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 109501, win 65535, length 0
15:18:45.734260 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 110961, win 65535, length 0
15:18:45.734266 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 137076:138536, ack 69, win 65535, length 1460: HTTP
15:18:45.734266 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 138536:139996, ack 69, win 65535, length 1460: HTTP
15:18:45.734266 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 139996:141456, ack 69, win 65535, length 1460: HTTP
15:18:45.734266 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 141456:142916, ack 69, win 65535, length 1460: HTTP
15:18:45.734266 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 142916:144376, ack 69, win 65535, length 1460: HTTP
15:18:45.734266 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 144376:145836, ack 69, win 65535, length 1460: HTTP
15:18:45.734266 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 145836:147296, ack 69, win 65535, length 1460: HTTP
15:18:45.734266 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 147296:148756, ack 69, win 65535, length 1460: HTTP
15:18:45.734276 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 148756:150216, ack 69, win 65535, length 1460: HTTP
15:18:45.734279 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 112421, win 65535, length 0
15:18:45.734282 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 113881, win 65535, length 0
15:18:45.734285 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 115341, win 65535, length 0
15:18:45.734290 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 150216:151676, ack 69, win 65535, length 1460: HTTP
15:18:45.734290 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 151676:153136, ack 69, win 65535, length 1460: HTTP
15:18:45.734290 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 153136:154596, ack 69, win 65535, length 1460: HTTP
15:18:45.734290 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 154596:156056, ack 69, win 65535, length 1460: HTTP
15:18:45.734290 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 156056:157516, ack 69, win 65535, length 1460: HTTP
15:18:45.734298 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 116801, win 65535, length 0
15:18:45.734302 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 118261, win 65535, length 0
15:18:45.734305 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 119721, win 65535, length 0
15:18:45.734310 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 121181, win 65535, length 0
15:18:45.734313 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 122641, win 65535, length 0
15:18:45.734316 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 124101, win 65535, length 0
15:18:45.734321 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 125561, win 65535, length 0
15:18:45.734326 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 127021, win 65535, length 0
15:18:45.734331 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 128481, win 65535, length 0
15:18:45.734335 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 129776, win 65535, length 0
15:18:45.734338 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 131236, win 65535, length 0
15:18:45.734341 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 157516:158976, ack 69, win 65535, length 1460: HTTP
15:18:45.734341 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 158976:160436, ack 69, win 65535, length 1460: HTTP
15:18:45.734348 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 132696, win 65535, length 0
15:18:45.734351 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 134156, win 65535, length 0
15:18:45.734355 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 135616, win 65535, length 0
15:18:45.734359 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 137076, win 65535, length 0
15:18:45.734362 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 138536, win 65535, length 0
15:18:45.734365 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 139996, win 65535, length 0
15:18:45.734370 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 141456, win 65535, length 0
15:18:45.734374 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 142916, win 65535, length 0
15:18:45.734378 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 144376, win 65535, length 0
15:18:45.734382 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 145836, win 65535, length 0
15:18:45.734385 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 147296, win 65535, length 0
15:18:45.734389 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 148756, win 65535, length 0
15:18:45.734393 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 150216, win 65535, length 0
15:18:45.734399 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 151676, win 65535, length 0
15:18:45.734404 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 153136, win 65535, length 0
15:18:45.734407 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 154596, win 65535, length 0
15:18:45.734410 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 156056, win 65535, length 0
15:18:45.734415 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 157516, win 65535, length 0
15:18:45.734418 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 158976, win 65535, length 0
15:18:45.734421 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 160436, win 65535, length 0
15:18:45.734566 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 160436:161896, ack 69, win 65535, length 1460: HTTP
15:18:45.734566 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 161896:163356, ack 69, win 65535, length 1460: HTTP
15:18:45.734566 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 163356:164816, ack 69, win 65535, length 1460: HTTP
15:18:45.734566 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 164816:166276, ack 69, win 65535, length 1460: HTTP
15:18:45.734566 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 166276:167736, ack 69, win 65535, length 1460: HTTP
15:18:45.734566 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 167736:169196, ack 69, win 65535, length 1460: HTTP
15:18:45.734566 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 169196:170656, ack 69, win 65535, length 1460: HTTP
15:18:45.734566 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 170656:172116, ack 69, win 65535, length 1460: HTTP
15:18:45.734586 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 172116:173576, ack 69, win 65535, length 1460: HTTP
15:18:45.734586 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 173576:175036, ack 69, win 65535, length 1460: HTTP
15:18:45.734586 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 175036:176496, ack 69, win 65535, length 1460: HTTP
15:18:45.734605 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 161896, win 65535, length 0
15:18:45.734612 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 163356, win 65535, length 0
15:18:45.734616 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 164816, win 65535, length 0
15:18:45.734623 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 166276, win 65535, length 0
15:18:45.734626 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 167736, win 65535, length 0
15:18:45.734629 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 169196, win 65535, length 0
15:18:45.734634 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 170656, win 65535, length 0
15:18:45.734638 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 172116, win 65535, length 0
15:18:45.734642 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 173576, win 65535, length 0
15:18:45.734646 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 175036, win 65535, length 0
15:18:45.734653 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 176496, win 65535, length 0
15:18:45.734776 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 176496:177956, ack 69, win 65535, length 1460: HTTP
15:18:45.734776 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 177956:179416, ack 69, win 65535, length 1460: HTTP
15:18:45.734776 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 179416:180876, ack 69, win 65535, length 1460: HTTP
15:18:45.734776 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 180876:182336, ack 69, win 65535, length 1460: HTTP
15:18:45.734776 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 182336:183796, ack 69, win 65535, length 1460: HTTP
15:18:45.734776 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 183796:185256, ack 69, win 65535, length 1460: HTTP
15:18:45.734776 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 185256:186716, ack 69, win 65535, length 1460: HTTP
15:18:45.734776 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 186716:188176, ack 69, win 65535, length 1460: HTTP
15:18:45.734794 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 188176:189636, ack 69, win 65535, length 1460: HTTP
15:18:45.734794 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 189636:191096, ack 69, win 65535, length 1460: HTTP
15:18:45.734794 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 191096:192556, ack 69, win 65535, length 1460: HTTP
15:18:45.734795 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 192556:194016, ack 69, win 65535, length 1460: HTTP
15:18:45.734795 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 194016:195311, ack 69, win 65535, length 1295: HTTP
15:18:45.734795 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 195311:196771, ack 69, win 65535, length 1460: HTTP
15:18:45.734795 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 196771:198231, ack 69, win 65535, length 1460: HTTP
15:18:45.734795 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 198231:199691, ack 69, win 65535, length 1460: HTTP
15:18:45.734805 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 199691:201151, ack 69, win 65535, length 1460: HTTP
15:18:45.734805 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 201151:202611, ack 69, win 65535, length 1460: HTTP
15:18:45.734805 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 202611:204071, ack 69, win 65535, length 1460: HTTP
15:18:45.734805 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], seq 204071:204903, ack 69, win 65535, length 832: HTTP
15:18:45.734824 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 177956, win 65535, length 0
15:18:45.734830 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 179416, win 65535, length 0
15:18:45.734834 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 180876, win 65535, length 0
15:18:45.734840 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 182336, win 65535, length 0
15:18:45.734844 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 183796, win 65535, length 0
15:18:45.734847 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 185256, win 65535, length 0
15:18:45.734851 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 186716, win 65535, length 0
15:18:45.734855 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 188176, win 65535, length 0
15:18:45.734952 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 189636, win 65535, length 0
15:18:45.734956 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 191096, win 65535, length 0
15:18:45.734960 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 192556, win 65535, length 0
15:18:45.734964 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 194016, win 65535, length 0
15:18:45.734968 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 195311, win 65535, length 0
15:18:45.734971 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 196771, win 65535, length 0
15:18:45.734976 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 198231, win 65535, length 0
15:18:45.734979 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 199691, win 65535, length 0
15:18:45.734982 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 201151, win 65535, length 0
15:18:45.734989 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 202611, win 65535, length 0
15:18:45.734993 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 204071, win 65535, length 0
15:18:45.734998 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 204903, win 65535, length 0
15:18:45.735267 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [F.], seq 204903, ack 69, win 65535, length 0
15:18:45.735293 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [.], ack 204904, win 65535, length 0
15:18:45.735648 eth1  Out IP 10.10.1.10.61561 > 10.10.3.10.8080: Flags [F.], seq 69, ack 204904, win 65535, length 0
15:18:45.735905 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.61561: Flags [.], ack 70, win 65535, length 0
15:19:14.522833 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [S], seq 2398057509, win 64240, options [mss 1460,sackOK,TS val 3121820122 ecr 0,nop,wscale 7], length 0
15:19:14.523823 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [S.], seq 2209239691, ack 2398057510, win 65535, options [mss 1460], length 0
15:19:14.523844 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 1, win 64240, length 0
15:19:14.523878 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [P.], seq 1:88, ack 1, win 64240, length 87: HTTP: GET /blob.bin HTTP/1.1
15:19:14.524471 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], ack 88, win 65535, length 0
15:19:14.524916 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 1:1461, ack 88, win 65535, length 1460: HTTP: HTTP/1.1 200 OK
15:19:14.524927 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 1461, win 65535, length 0
15:19:14.525518 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 1461:2921, ack 88, win 65535, length 1460: HTTP
15:19:14.525529 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 2921, win 65535, length 0
15:19:14.525518 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 2921:4381, ack 88, win 65535, length 1460: HTTP
15:19:14.525532 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 4381, win 65535, length 0
15:19:14.526195 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 4381:5841, ack 88, win 65535, length 1460: HTTP
15:19:14.526206 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 5841, win 65535, length 0
15:19:14.526195 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 5841:7301, ack 88, win 65535, length 1460: HTTP
15:19:14.526210 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 7301, win 65535, length 0
15:19:14.526195 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 7301:8761, ack 88, win 65535, length 1460: HTTP
15:19:14.526216 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 8761, win 65535, length 0
15:19:14.526196 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 8761:10221, ack 88, win 65535, length 1460: HTTP
15:19:14.526218 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 10221, win 65535, length 0
15:19:14.526897 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 10221:11681, ack 88, win 65535, length 1460: HTTP
15:19:14.526909 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 11681, win 65535, length 0
15:19:14.526897 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 11681:13141, ack 88, win 65535, length 1460: HTTP
15:19:14.526913 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 13141, win 65535, length 0
15:19:14.526897 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 13141:14601, ack 88, win 65535, length 1460: HTTP
15:19:14.526915 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 14601, win 65535, length 0
15:19:14.526897 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 14601:16061, ack 88, win 65535, length 1460: HTTP
15:19:14.526917 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 16061, win 65535, length 0
15:19:14.526897 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 16061:17521, ack 88, win 65535, length 1460: HTTP
15:19:14.526919 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 17521, win 65535, length 0
15:19:14.526897 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 17521:18981, ack 88, win 65535, length 1460: HTTP
15:19:14.526921 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 18981, win 65535, length 0
15:19:14.526897 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 18981:20441, ack 88, win 65535, length 1460: HTTP
15:19:14.526923 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 20441, win 65535, length 0
15:19:14.526897 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 20441:21901, ack 88, win 65535, length 1460: HTTP
15:19:14.526925 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 21901, win 65535, length 0
15:19:14.527835 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 21901:23361, ack 88, win 65535, length 1460: HTTP
15:19:14.527859 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 23361, win 65535, length 0
15:19:14.527836 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 23361:24821, ack 88, win 65535, length 1460: HTTP
15:19:14.527862 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 24821, win 65535, length 0
15:19:14.527836 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 24821:26281, ack 88, win 65535, length 1460: HTTP
15:19:14.527864 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 26281, win 65535, length 0
15:19:14.527836 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 26281:27741, ack 88, win 65535, length 1460: HTTP
15:19:14.527866 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 27741, win 65535, length 0
15:19:14.527836 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 27741:29201, ack 88, win 65535, length 1460: HTTP
15:19:14.527868 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 29201, win 65535, length 0
15:19:14.527836 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 29201:30661, ack 88, win 65535, length 1460: HTTP
15:19:14.527869 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 30661, win 65535, length 0
15:19:14.527836 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 30661:32121, ack 88, win 65535, length 1460: HTTP
15:19:14.527871 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 32121, win 65535, length 0
15:19:14.527836 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 32121:33581, ack 88, win 65535, length 1460: HTTP
15:19:14.527876 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 33581:35041, ack 88, win 65535, length 1460: HTTP
15:19:14.527876 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 35041:36501, ack 88, win 65535, length 1460: HTTP
15:19:14.527876 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 36501:37961, ack 88, win 65535, length 1460: HTTP
15:19:14.527877 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 37961:39421, ack 88, win 65535, length 1460: HTTP
15:19:14.527877 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 39421:40881, ack 88, win 65535, length 1460: HTTP
15:19:14.527877 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 40881:42341, ack 88, win 65535, length 1460: HTTP
15:19:14.527877 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 42341:43801, ack 88, win 65535, length 1460: HTTP
15:19:14.527877 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 43801:45261, ack 88, win 65535, length 1460: HTTP
15:19:14.527905 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 45261, win 65535, length 0
15:19:14.528746 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 45261:46721, ack 88, win 65535, length 1460: HTTP
15:19:14.528746 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 46721:48181, ack 88, win 65535, length 1460: HTTP
15:19:14.528746 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 48181:49641, ack 88, win 65535, length 1460: HTTP
15:19:14.528746 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 49641:51101, ack 88, win 65535, length 1460: HTTP
15:19:14.528746 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 51101:52561, ack 88, win 65535, length 1460: HTTP
15:19:14.528746 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 52561:54021, ack 88, win 65535, length 1460: HTTP
15:19:14.528746 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 54021:55481, ack 88, win 65535, length 1460: HTTP
15:19:14.528746 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 55481:56941, ack 88, win 65535, length 1460: HTTP
15:19:14.528764 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 56941:58401, ack 88, win 65535, length 1460: HTTP
15:19:14.528764 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 58401:59861, ack 88, win 65535, length 1460: HTTP
15:19:14.528764 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 59861:61321, ack 88, win 65535, length 1460: HTTP
15:19:14.528764 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 61321:62781, ack 88, win 65535, length 1460: HTTP
15:19:14.528764 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 62781:64241, ack 88, win 65535, length 1460: HTTP
15:19:14.528764 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 64241:65701, ack 88, win 65535, length 1460: HTTP
15:19:14.528764 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 65701:67161, ack 88, win 65535, length 1460: HTTP
15:19:14.528764 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 67161:68621, ack 88, win 65535, length 1460: HTTP
15:19:14.528774 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 68621:70081, ack 88, win 65535, length 1460: HTTP
15:19:14.528774 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 70081:71541, ack 88, win 65535, length 1460: HTTP
15:19:14.528774 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 71541:73001, ack 88, win 65535, length 1460: HTTP
15:19:14.528774 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 73001:74461, ack 88, win 65535, length 1460: HTTP
15:19:14.528774 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 74461:75921, ack 88, win 65535, length 1460: HTTP
15:19:14.528774 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 75921:77381, ack 88, win 65535, length 1460: HTTP
15:19:14.528774 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 77381:78841, ack 88, win 65535, length 1460: HTTP
15:19:14.528774 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 78841:80301, ack 88, win 65535, length 1460: HTTP
15:19:14.528797 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 80301, win 65535, length 0
15:19:14.529510 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 80301:81761, ack 88, win 65535, length 1460: HTTP
15:19:14.529510 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 81761:83221, ack 88, win 65535, length 1460: HTTP
15:19:14.529510 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 83221:84681, ack 88, win 65535, length 1460: HTTP
15:19:14.529510 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 84681:86141, ack 88, win 65535, length 1460: HTTP
15:19:14.529510 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 86141:87601, ack 88, win 65535, length 1460: HTTP
15:19:14.529510 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 87601:89061, ack 88, win 65535, length 1460: HTTP
15:19:14.529511 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 89061:90521, ack 88, win 65535, length 1460: HTTP
15:19:14.529511 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 90521:91981, ack 88, win 65535, length 1460: HTTP
15:19:14.529533 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 91981:93441, ack 88, win 65535, length 1460: HTTP
15:19:14.529533 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 93441:94901, ack 88, win 65535, length 1460: HTTP
15:19:14.529533 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 94901:96361, ack 88, win 65535, length 1460: HTTP
15:19:14.529533 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 96361:97821, ack 88, win 65535, length 1460: HTTP
15:19:14.529533 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 97821:99281, ack 88, win 65535, length 1460: HTTP
15:19:14.529533 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 99281:100741, ack 88, win 65535, length 1460: HTTP
15:19:14.529533 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 100741:102201, ack 88, win 65535, length 1460: HTTP
15:19:14.529533 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 102201:103661, ack 88, win 65535, length 1460: HTTP
15:19:14.529542 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 103661:105121, ack 88, win 65535, length 1460: HTTP
15:19:14.529542 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 105121:106581, ack 88, win 65535, length 1460: HTTP
15:19:14.529542 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 106581:108041, ack 88, win 65535, length 1460: HTTP
15:19:14.529542 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 108041:109501, ack 88, win 65535, length 1460: HTTP
15:19:14.529542 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 109501:110961, ack 88, win 65535, length 1460: HTTP
15:19:14.529542 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 110961:112421, ack 88, win 65535, length 1460: HTTP
15:19:14.529542 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 112421:113881, ack 88, win 65535, length 1460: HTTP
15:19:14.529542 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 113881:115341, ack 88, win 65535, length 1460: HTTP
15:19:14.529548 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 115341:116801, ack 88, win 65535, length 1460: HTTP
15:19:14.529579 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 116801, win 65535, length 0
15:19:14.530252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 116801:118261, ack 88, win 65535, length 1460: HTTP
15:19:14.530252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 118261:119721, ack 88, win 65535, length 1460: HTTP
15:19:14.530252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 119721:121181, ack 88, win 65535, length 1460: HTTP
15:19:14.530252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 121181:122641, ack 88, win 65535, length 1460: HTTP
15:19:14.530252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 122641:124101, ack 88, win 65535, length 1460: HTTP
15:19:14.530252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 124101:125561, ack 88, win 65535, length 1460: HTTP
15:19:14.530252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 125561:127021, ack 88, win 65535, length 1460: HTTP
15:19:14.530252 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 127021:128481, ack 88, win 65535, length 1460: HTTP
15:19:14.530271 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 128481:129941, ack 88, win 65535, length 1460: HTTP
15:19:14.530271 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 129941:131401, ack 88, win 65535, length 1460: HTTP
15:19:14.530271 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 131401:132861, ack 88, win 65535, length 1460: HTTP
15:19:14.530271 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 132861:134321, ack 88, win 65535, length 1460: HTTP
15:19:14.530271 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 134321:135781, ack 88, win 65535, length 1460: HTTP
15:19:14.530271 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 135781:137241, ack 88, win 65535, length 1460: HTTP
15:19:14.530271 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 137241:138701, ack 88, win 65535, length 1460: HTTP
15:19:14.530271 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 138701:140161, ack 88, win 65535, length 1460: HTTP
15:19:14.530281 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 140161:141621, ack 88, win 65535, length 1460: HTTP
15:19:14.530281 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 141621:143081, ack 88, win 65535, length 1460: HTTP
15:19:14.530281 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 143081:144541, ack 88, win 65535, length 1460: HTTP
15:19:14.530281 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 144541:146001, ack 88, win 65535, length 1460: HTTP
15:19:14.530281 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 146001:147461, ack 88, win 65535, length 1460: HTTP
15:19:14.530281 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 147461:148921, ack 88, win 65535, length 1460: HTTP
15:19:14.530281 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 148921:150381, ack 88, win 65535, length 1460: HTTP
15:19:14.530281 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 150381:151841, ack 88, win 65535, length 1460: HTTP
15:19:14.530288 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 151841:153301, ack 88, win 65535, length 1460: HTTP
15:19:14.530289 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 153301:154761, ack 88, win 65535, length 1460: HTTP
15:19:14.530311 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 154761, win 65535, length 0
15:19:14.531125 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 154761:156221, ack 88, win 65535, length 1460: HTTP
15:19:14.531125 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 156221:157681, ack 88, win 65535, length 1460: HTTP
15:19:14.531125 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 157681:159141, ack 88, win 65535, length 1460: HTTP
15:19:14.531125 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 159141:160601, ack 88, win 65535, length 1460: HTTP
15:19:14.531125 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 160601:162061, ack 88, win 65535, length 1460: HTTP
15:19:14.531125 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 162061:163521, ack 88, win 65535, length 1460: HTTP
15:19:14.531125 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 163521:164981, ack 88, win 65535, length 1460: HTTP
15:19:14.531125 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 164981:166441, ack 88, win 65535, length 1460: HTTP
15:19:14.531143 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 166441:167901, ack 88, win 65535, length 1460: HTTP
15:19:14.531143 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 167901:169361, ack 88, win 65535, length 1460: HTTP
15:19:14.531143 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 169361:170821, ack 88, win 65535, length 1460: HTTP
15:19:14.531143 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 170821:172281, ack 88, win 65535, length 1460: HTTP
15:19:14.531143 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 172281:173741, ack 88, win 65535, length 1460: HTTP
15:19:14.531143 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 173741:175201, ack 88, win 65535, length 1460: HTTP
15:19:14.531143 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 175201:176661, ack 88, win 65535, length 1460: HTTP
15:19:14.531143 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 176661:178121, ack 88, win 65535, length 1460: HTTP
15:19:14.531152 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 178121:179581, ack 88, win 65535, length 1460: HTTP
15:19:14.531152 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 179581:181041, ack 88, win 65535, length 1460: HTTP
15:19:14.531152 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 181041:182501, ack 88, win 65535, length 1460: HTTP
15:19:14.531152 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 182501:183961, ack 88, win 65535, length 1460: HTTP
15:19:14.531152 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 183961:185421, ack 88, win 65535, length 1460: HTTP
15:19:14.531152 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 185421:186881, ack 88, win 65535, length 1460: HTTP
15:19:14.531152 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 186881:188341, ack 88, win 65535, length 1460: HTTP
15:19:14.531152 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 188341:189801, ack 88, win 65535, length 1460: HTTP
15:19:14.531160 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 189801:191261, ack 88, win 65535, length 1460: HTTP
15:19:14.531160 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 191261:192721, ack 88, win 65535, length 1460: HTTP
15:19:14.531160 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 192721:194181, ack 88, win 65535, length 1460: HTTP
15:19:14.531725 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 194181, win 65535, length 0
15:19:14.532538 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 194181:195641, ack 88, win 65535, length 1460: HTTP
15:19:14.532547 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 195641, win 65535, length 0
15:19:14.532538 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 195641:197101, ack 88, win 65535, length 1460: HTTP
15:19:14.532550 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 197101, win 65535, length 0
15:19:14.532538 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 197101:198561, ack 88, win 65535, length 1460: HTTP
15:19:14.532552 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 198561, win 65535, length 0
15:19:14.532538 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 198561:200021, ack 88, win 65535, length 1460: HTTP
15:19:14.532554 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 200021, win 65535, length 0
15:19:14.532538 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 200021:201481, ack 88, win 65535, length 1460: HTTP
15:19:14.532556 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 201481, win 65535, length 0
15:19:14.532538 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 201481:202941, ack 88, win 65535, length 1460: HTTP
15:19:14.532558 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 202941, win 65535, length 0
15:19:14.532538 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 202941:204401, ack 88, win 65535, length 1460: HTTP
15:19:14.532560 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 204401, win 65535, length 0
15:19:14.532538 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], seq 204401:204903, ack 88, win 65535, length 502: HTTP
15:19:14.532562 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [.], ack 204903, win 65535, length 0
15:19:14.533403 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [F.], seq 204903, ack 88, win 65535, length 0
15:19:14.533669 eth1  Out IP 10.10.1.10.58934 > 10.10.3.10.8080: Flags [F.], seq 88, ack 204904, win 65535, length 0
15:19:14.534222 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.58934: Flags [.], ack 89, win 65535, length 0
15:19:21.085134 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [S], seq 907308356, win 64240, options [mss 1460,sackOK,TS val 4144313121 ecr 0,nop,wscale 7], length 0
15:19:21.086050 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [S.], seq 2693174485, ack 907308357, win 65535, options [mss 1460], length 0
15:19:21.086076 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 1, win 64240, length 0
15:19:21.086165 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [P.], seq 1:139, ack 1, win 64240, length 138: HTTP: GET /blob.bin HTTP/1.1
15:19:21.086860 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], ack 139, win 65535, length 0
15:19:21.087299 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 1:1461, ack 139, win 65535, length 1460: HTTP: HTTP/1.1 200 OK
15:19:21.087317 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 1461, win 65535, length 0
15:19:21.088110 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 1461:2921, ack 139, win 65535, length 1460: HTTP
15:19:21.088127 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 2921, win 65535, length 0
15:19:21.088110 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 2921:4381, ack 139, win 65535, length 1460: HTTP
15:19:21.088132 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 4381, win 65535, length 0
15:19:21.088743 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 4381:5841, ack 139, win 65535, length 1460: HTTP
15:19:21.088762 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 5841, win 65535, length 0
15:19:21.088744 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 5841:7301, ack 139, win 65535, length 1460: HTTP
15:19:21.088767 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 7301, win 65535, length 0
15:19:21.088744 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 7301:8761, ack 139, win 65535, length 1460: HTTP
15:19:21.088770 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 8761, win 65535, length 0
15:19:21.088744 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 8761:10221, ack 139, win 65535, length 1460: HTTP
15:19:21.088772 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 10221, win 65535, length 0
15:19:21.089393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 10221:11681, ack 139, win 65535, length 1460: HTTP
15:19:21.089401 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 11681, win 65535, length 0
15:19:21.089393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 11681:13141, ack 139, win 65535, length 1460: HTTP
15:19:21.089404 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 13141, win 65535, length 0
15:19:21.089393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 13141:14601, ack 139, win 65535, length 1460: HTTP
15:19:21.089407 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 14601, win 65535, length 0
15:19:21.089393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 14601:16061, ack 139, win 65535, length 1460: HTTP
15:19:21.089409 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 16061, win 65535, length 0
15:19:21.089393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 16061:17521, ack 139, win 65535, length 1460: HTTP
15:19:21.089411 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 17521, win 65535, length 0
15:19:21.089393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 17521:18981, ack 139, win 65535, length 1460: HTTP
15:19:21.089414 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 18981, win 65535, length 0
15:19:21.089393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 18981:20441, ack 139, win 65535, length 1460: HTTP
15:19:21.089416 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 20441, win 65535, length 0
15:19:21.089393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 20441:21901, ack 139, win 65535, length 1460: HTTP
15:19:21.089419 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 21901, win 65535, length 0
15:19:21.090157 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 21901:23361, ack 139, win 65535, length 1460: HTTP
15:19:21.090164 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 23361, win 65535, length 0
15:19:21.090158 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 23361:24821, ack 139, win 65535, length 1460: HTTP
15:19:21.090167 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 24821, win 65535, length 0
15:19:21.090158 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 24821:26281, ack 139, win 65535, length 1460: HTTP
15:19:21.090169 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 26281, win 65535, length 0
15:19:21.090158 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 26281:27741, ack 139, win 65535, length 1460: HTTP
15:19:21.090171 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 27741, win 65535, length 0
15:19:21.090158 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 27741:29201, ack 139, win 65535, length 1460: HTTP
15:19:21.090173 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 29201, win 65535, length 0
15:19:21.090158 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 29201:30661, ack 139, win 65535, length 1460: HTTP
15:19:21.090175 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 30661, win 65535, length 0
15:19:21.090158 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 30661:32121, ack 139, win 65535, length 1460: HTTP
15:19:21.090178 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 32121, win 65535, length 0
15:19:21.090158 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 32121:33581, ack 139, win 65535, length 1460: HTTP
15:19:21.090196 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 33581:35041, ack 139, win 65535, length 1460: HTTP
15:19:21.090196 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 35041:36501, ack 139, win 65535, length 1460: HTTP
15:19:21.090196 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 36501:37961, ack 139, win 65535, length 1460: HTTP
15:19:21.090197 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 37961:39421, ack 139, win 65535, length 1460: HTTP
15:19:21.090197 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 39421:40881, ack 139, win 65535, length 1460: HTTP
15:19:21.090197 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 40881:42341, ack 139, win 65535, length 1460: HTTP
15:19:21.090197 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 42341:43801, ack 139, win 65535, length 1460: HTTP
15:19:21.090197 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 43801:45261, ack 139, win 65535, length 1460: HTTP
15:19:21.090220 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 45261, win 65535, length 0
15:19:21.091312 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 45261:46721, ack 139, win 65535, length 1460: HTTP
15:19:21.091312 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 46721:48181, ack 139, win 65535, length 1460: HTTP
15:19:21.091312 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 48181:49641, ack 139, win 65535, length 1460: HTTP
15:19:21.091312 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 49641:51101, ack 139, win 65535, length 1460: HTTP
15:19:21.091312 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 51101:52561, ack 139, win 65535, length 1460: HTTP
15:19:21.091312 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 52561:54021, ack 139, win 65535, length 1460: HTTP
15:19:21.091312 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 54021:55481, ack 139, win 65535, length 1460: HTTP
15:19:21.091312 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 55481:56941, ack 139, win 65535, length 1460: HTTP
15:19:21.091340 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 56941:58401, ack 139, win 65535, length 1460: HTTP
15:19:21.091341 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 58401:59861, ack 139, win 65535, length 1460: HTTP
15:19:21.091341 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 59861:61321, ack 139, win 65535, length 1460: HTTP
15:19:21.091341 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 61321:62781, ack 139, win 65535, length 1460: HTTP
15:19:21.091341 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 62781:64241, ack 139, win 65535, length 1460: HTTP
15:19:21.091341 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 64241:65701, ack 139, win 65535, length 1460: HTTP
15:19:21.091341 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 65701:67161, ack 139, win 65535, length 1460: HTTP
15:19:21.091341 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 67161:68621, ack 139, win 65535, length 1460: HTTP
15:19:21.091352 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 68621:70081, ack 139, win 65535, length 1460: HTTP
15:19:21.091353 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 70081:71541, ack 139, win 65535, length 1460: HTTP
15:19:21.091353 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 71541:73001, ack 139, win 65535, length 1460: HTTP
15:19:21.091353 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 73001:74461, ack 139, win 65535, length 1460: HTTP
15:19:21.091353 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 74461:75921, ack 139, win 65535, length 1460: HTTP
15:19:21.091353 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 75921:77381, ack 139, win 65535, length 1460: HTTP
15:19:21.091353 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 77381:78841, ack 139, win 65535, length 1460: HTTP
15:19:21.091353 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 78841:80301, ack 139, win 65535, length 1460: HTTP
15:19:21.091395 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 80301, win 65535, length 0
15:19:21.092452 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 80301:81761, ack 139, win 65535, length 1460: HTTP
15:19:21.092452 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 81761:83221, ack 139, win 65535, length 1460: HTTP
15:19:21.092452 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 83221:84681, ack 139, win 65535, length 1460: HTTP
15:19:21.092452 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 84681:86141, ack 139, win 65535, length 1460: HTTP
15:19:21.092453 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 86141:87601, ack 139, win 65535, length 1460: HTTP
15:19:21.092453 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 87601:89061, ack 139, win 65535, length 1460: HTTP
15:19:21.092453 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 89061:90521, ack 139, win 65535, length 1460: HTTP
15:19:21.092453 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 90521:91981, ack 139, win 65535, length 1460: HTTP
15:19:21.092483 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 91981:93441, ack 139, win 65535, length 1460: HTTP
15:19:21.092483 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 93441:94901, ack 139, win 65535, length 1460: HTTP
15:19:21.092483 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 94901:96361, ack 139, win 65535, length 1460: HTTP
15:19:21.092483 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 96361:97821, ack 139, win 65535, length 1460: HTTP
15:19:21.092483 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 97821:99281, ack 139, win 65535, length 1460: HTTP
15:19:21.092484 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 99281:100741, ack 139, win 65535, length 1460: HTTP
15:19:21.092484 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 100741:102201, ack 139, win 65535, length 1460: HTTP
15:19:21.092484 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 102201:103661, ack 139, win 65535, length 1460: HTTP
15:19:21.092494 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 103661:105121, ack 139, win 65535, length 1460: HTTP
15:19:21.092494 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 105121:106581, ack 139, win 65535, length 1460: HTTP
15:19:21.092494 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 106581:108041, ack 139, win 65535, length 1460: HTTP
15:19:21.092494 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 108041:109501, ack 139, win 65535, length 1460: HTTP
15:19:21.092494 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 109501:110961, ack 139, win 65535, length 1460: HTTP
15:19:21.092494 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 110961:112421, ack 139, win 65535, length 1460: HTTP
15:19:21.092494 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 112421:113881, ack 139, win 65535, length 1460: HTTP
15:19:21.092494 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 113881:115341, ack 139, win 65535, length 1460: HTTP
15:19:21.092503 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 115341:116801, ack 139, win 65535, length 1460: HTTP
15:19:21.092541 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 116801, win 65535, length 0
15:19:21.093704 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 116801:118261, ack 139, win 65535, length 1460: HTTP
15:19:21.093705 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 118261:119721, ack 139, win 65535, length 1460: HTTP
15:19:21.093705 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 119721:121181, ack 139, win 65535, length 1460: HTTP
15:19:21.093705 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 121181:122641, ack 139, win 65535, length 1460: HTTP
15:19:21.093705 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 122641:124101, ack 139, win 65535, length 1460: HTTP
15:19:21.093705 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 124101:125561, ack 139, win 65535, length 1460: HTTP
15:19:21.093705 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 125561:127021, ack 139, win 65535, length 1460: HTTP
15:19:21.093705 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 127021:128481, ack 139, win 65535, length 1460: HTTP
15:19:21.093754 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 128481:129941, ack 139, win 65535, length 1460: HTTP
15:19:21.093754 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 129941:131401, ack 139, win 65535, length 1460: HTTP
15:19:21.093754 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 131401:132861, ack 139, win 65535, length 1460: HTTP
15:19:21.093754 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 132861:134321, ack 139, win 65535, length 1460: HTTP
15:19:21.093754 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 134321:135781, ack 139, win 65535, length 1460: HTTP
15:19:21.093754 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 135781:137241, ack 139, win 65535, length 1460: HTTP
15:19:21.093754 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 137241:138701, ack 139, win 65535, length 1460: HTTP
15:19:21.093754 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 138701:140161, ack 139, win 65535, length 1460: HTTP
15:19:21.093777 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 140161:141621, ack 139, win 65535, length 1460: HTTP
15:19:21.093777 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 141621:143081, ack 139, win 65535, length 1460: HTTP
15:19:21.093777 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 143081:144541, ack 139, win 65535, length 1460: HTTP
15:19:21.093777 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 144541:146001, ack 139, win 65535, length 1460: HTTP
15:19:21.093777 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 146001:147461, ack 139, win 65535, length 1460: HTTP
15:19:21.093777 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 147461:148921, ack 139, win 65535, length 1460: HTTP
15:19:21.093777 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 148921:150381, ack 139, win 65535, length 1460: HTTP
15:19:21.093777 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 150381:151841, ack 139, win 65535, length 1460: HTTP
15:19:21.093791 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 151841:153301, ack 139, win 65535, length 1460: HTTP
15:19:21.093792 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 153301:154761, ack 139, win 65535, length 1460: HTTP
15:19:21.093848 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 154761, win 65535, length 0
15:19:21.095358 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 154761:156221, ack 139, win 65535, length 1460: HTTP
15:19:21.095358 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 156221:157681, ack 139, win 65535, length 1460: HTTP
15:19:21.095358 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 157681:159141, ack 139, win 65535, length 1460: HTTP
15:19:21.095358 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 159141:160601, ack 139, win 65535, length 1460: HTTP
15:19:21.095358 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 160601:162061, ack 139, win 65535, length 1460: HTTP
15:19:21.095358 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 162061:163521, ack 139, win 65535, length 1460: HTTP
15:19:21.095358 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 163521:164981, ack 139, win 65535, length 1460: HTTP
15:19:21.095358 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 164981:166441, ack 139, win 65535, length 1460: HTTP
15:19:21.095383 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 166441:167901, ack 139, win 65535, length 1460: HTTP
15:19:21.095383 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 167901:169361, ack 139, win 65535, length 1460: HTTP
15:19:21.095383 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 169361:170821, ack 139, win 65535, length 1460: HTTP
15:19:21.095383 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 170821:172281, ack 139, win 65535, length 1460: HTTP
15:19:21.095383 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 172281:173741, ack 139, win 65535, length 1460: HTTP
15:19:21.095383 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 173741:175201, ack 139, win 65535, length 1460: HTTP
15:19:21.095384 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 175201:176661, ack 139, win 65535, length 1460: HTTP
15:19:21.095384 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 176661:178121, ack 139, win 65535, length 1460: HTTP
15:19:21.095393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 178121:179581, ack 139, win 65535, length 1460: HTTP
15:19:21.095393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 179581:181041, ack 139, win 65535, length 1460: HTTP
15:19:21.095393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 181041:182501, ack 139, win 65535, length 1460: HTTP
15:19:21.095393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 182501:183961, ack 139, win 65535, length 1460: HTTP
15:19:21.095393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 183961:185421, ack 139, win 65535, length 1460: HTTP
15:19:21.095393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 185421:186881, ack 139, win 65535, length 1460: HTTP
15:19:21.095393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 186881:188341, ack 139, win 65535, length 1460: HTTP
15:19:21.095393 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 188341:189801, ack 139, win 65535, length 1460: HTTP
15:19:21.095404 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 189801:191261, ack 139, win 65535, length 1460: HTTP
15:19:21.095404 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 191261:192721, ack 139, win 65535, length 1460: HTTP
15:19:21.095404 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 192721:194181, ack 139, win 65535, length 1460: HTTP
15:19:21.095432 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 194181, win 65535, length 0
15:19:21.096041 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 194181:195641, ack 139, win 65535, length 1460: HTTP
15:19:21.096051 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 195641, win 65535, length 0
15:19:21.096041 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 195641:197101, ack 139, win 65535, length 1460: HTTP
15:19:21.096054 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 197101, win 65535, length 0
15:19:21.096041 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 197101:198561, ack 139, win 65535, length 1460: HTTP
15:19:21.096057 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 198561, win 65535, length 0
15:19:21.096041 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 198561:200021, ack 139, win 65535, length 1460: HTTP
15:19:21.096059 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 200021, win 65535, length 0
15:19:21.096041 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 200021:201481, ack 139, win 65535, length 1460: HTTP
15:19:21.096061 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 201481, win 65535, length 0
15:19:21.096041 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 201481:202941, ack 139, win 65535, length 1460: HTTP
15:19:21.096063 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 202941, win 65535, length 0
15:19:21.096041 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 202941:204401, ack 139, win 65535, length 1460: HTTP
15:19:21.096065 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 204401, win 65535, length 0
15:19:21.096041 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], seq 204401:204903, ack 139, win 65535, length 502: HTTP
15:19:21.096071 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 204903, win 65535, length 0
15:19:21.096209 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [F.], seq 139, ack 204903, win 65535, length 0
15:19:21.097130 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [F.], seq 204903, ack 139, win 65535, length 0
15:19:21.097136 eth1  Out IP 10.10.1.10.35056 > 10.10.3.10.8080: Flags [.], ack 204904, win 65535, length 0
15:19:21.097130 eth2  In  IP 10.10.3.10.8080 > 10.10.1.10.35056: Flags [.], ack 140, win 65535, length 0
