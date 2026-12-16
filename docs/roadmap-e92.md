# E9.2 · Simulation SDK for AIVERSE 5.0

Move the queue and warehouse clocks, the outstanding work per aisle and
the process scenario definition into the engine World. Keep the existing
C++ batch calls, schema 1 report, seed contract and Vision CSV v1.
Use the engine process library for every discrete-event solve.

Acceptance covers independent scenarios in one world, deterministic
ordering, deep and copy-on-write rollback, invalid transitions, generation
checks, package installation and native versus WebAssembly output. Verify
the sandbox against 5.0 before declaring Studio compatibility.
