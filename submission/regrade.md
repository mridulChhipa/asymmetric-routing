# Regrade request — COL334 Assignment 3

Mridul Chhipa, 2024CS10411
Harsh Verma, 2024CS10499

This upload puts back files that were left out of our last Gradescope submission, and changes one line of `src/http/server.cpp` to fix a bug we found while re-testing. Apart from that line, the source code is the same as in our earlier complete Gradescope submission.

## Files put back

The last Gradescope submission did not compile because these files were missing from the zip:

- `src/tcp/ipv4_header.hpp`
- `src/tcp/ipv4_header.cpp`
- `src/http/server.hpp`
- `src/http/client.hpp`

Those same files were already in an earlier Gradescope submission, and our git history shows they were already part of the project. `make` compiles `src/tcp/ipv4_header.cpp` into both the client and the server. That file includes `src/tcp/ipv4_header.hpp`, and the HTTP sources include `src/http/client.hpp` and `src/http/server.hpp`. 

With those files absent, the autograder could not build the binaries, so the tests did not run on our implementation.

## The one-line change

In `makeResponse` in `src/http/server.cpp`:

```diff
-    const std::string_view path = request.target.substr(0, query);
+    const std::string_view path = std::string_view{request.target}.substr(0, query);
```

**When it triggers.** Only for request paths (the part before any `?`) of 16 characters or more, such as `/abcdefghijk.txt`.  Shorter paths were always answered correctly, and the fix does not change them.

**Why.** The cause is a C++ pitfall, though the mistake was ours. `substr` returns a temporary string, and we kept a `string_view` into it, which dangles once the temporary is destroyed at the end of the line.



Please regrade this submission. It is the same code as our earlier complete submission, with the four omitted files added back and this one-line fix.
