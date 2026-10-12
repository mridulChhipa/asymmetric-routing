http client
    - parser = line, url , dns, header
    - body
    - output

transfer encoding 
rfc - 7230, 9112


## Testing Client and Server

### Standard HTTP Server
- Router 1 and Router 2:
    1. cd ~/asymmetric-routing
    2. For R1: sudo ./netcfg/r1.sh eth1 eth2  
       For R2: sudo ./netcfg/r2.sh eth1 eth2 eth3

- Server:
    1. cd ~/asymmetric-routing && make && chmod +x netcfg/*.sh client/run-client server/run-server
    2. sudo ./netcfg/server.sh eth1
    3. sudo iptables -A OUTPUT -p tcp --sport 8080 --tcp-flags RST RST -j DROP
    4. mkdir www && cd www && python3 -m http.server 8000 --bind 10.10.3.10
    5. printf '%s\n' '<!doctype html><html><body><h1>assignment 3</h1></body></html>' > www/index.html
    6. dd if=/dev/urandom of=www/blob.bin bs=1024 count=200

    7. sudo ./server/run-server -p 8080 -d ./www --log server.log

- Client:
    1. cd ~/asymmetric-routing && make && chmod +x netcfg/*.sh client/run-client server/run-server
    2. sudo ./netcfg/client.sh eth1 eth2
    3. sudo iptables -A OUTPUT -p tcp --tcp-flags RST RST --sport 61000:65535 -j DROP
    4. sudo ethtool -K eth2 gro off lro off
    5. sudo ./client/run-client 'http://10.10.3.10:8000/index.html' -o html-from-client.html --log client-html.log; echo "html_exit:$?"
    6. sudo ./client/run-client 'http://10.10.3.10:8000/blob.bin' -o bin-from-client.bin --log client-bin.log; echo "bin_exit:$?"
    7. curl -o html-from-curl.html 'http://10.10.3.10:8000/index.html'
    8. curl -o bin-from-curl.bin 'http://10.10.3.10:8000/blob.bin'
    9. md5sum html-from-client.html html-from-curl.html
    10. md5sum bin-from-client.bin bin-from-curl.bin
    
    11. Terminal 1: sudo tcpdump -nn -i any 'host 10.10.3.10 and tcp'
    12. Terminal 2: 
        sudo ./client/run-client 'http://10.10.3.10:8080/blob.bin' -o ours.bin --log ours.log; echo "ours_exit:$?"
        curl -o curl.bin 'http://10.10.3.10:8080/blob.bin'
        wget -O wget.bin 'http://10.10.3.10:8080/blob.bin'
        md5sum ours.bin curl.bin wget.bin

    

