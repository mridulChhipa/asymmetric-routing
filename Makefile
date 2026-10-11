# Builds the HTTP client and server. `make` is run from the repository root.
CXX      := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -O2

TCP_SRC := src/tcp/ipv4_header.cpp src/tcp/tcp.cpp
TCP_HDR := src/tcp/ipv4_header.hpp src/tcp/tcp.hpp

.PHONY: all clean

all: build/http-client build/http-server

build/http-client: src/http/client.cpp src/http/client.hpp $(TCP_SRC) $(TCP_HDR)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ src/http/client.cpp $(TCP_SRC)

build/http-server: src/http/server.cpp src/http/server.hpp $(TCP_SRC) $(TCP_HDR)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ src/http/server.cpp $(TCP_SRC)

clean:
	rm -rf build
