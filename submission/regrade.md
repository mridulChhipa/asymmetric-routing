# Regrade request — COL334 Assignment 3

Mridul Chhipa, 2024CS10411
Harsh Verma, 2024CS10499

The source code is unchanged. This upload only puts back files that were left out of our last Gradescope submission. Those same files were already in an earlier Gradescope submission, and our git history shows they were already part of the project.

The last Gradescope submission did not compile because these files were missing from the zip:

- `src/tcp/ipv4_header.hpp`
- `src/tcp/ipv4_header.cpp`
- `src/http/server.hpp`
- `src/http/client.hpp`

`make` compiles `src/tcp/ipv4_header.cpp` into both the client and the server. That file includes `src/tcp/ipv4_header.hpp`, and the HTTP sources include `src/http/client.hpp` and `src/http/server.hpp`. With those files absent, the autograder could not build the binaries, so the tests did not run on our implementation.

Please regrade this submission. It is the same code as that earlier complete submission, with the four omitted files added back so that it compiles.
