# E9.2 · Simulation SDK for AIVERSE 5.0

Move the queue and warehouse clocks, the outstanding work per aisle and
the process scenario definition into the engine World. Keep the existing
C++ batch calls, schema 1 report, seed contract and Vision CSV v1.
Use the engine process library for every discrete-event solve.

Acceptance covers independent scenarios in one world, deterministic
ordering, deep and copy-on-write rollback, invalid transitions, generation
checks, package installation and native versus WebAssembly output. Verify
the sandbox against 5.0 before declaring Studio compatibility.

## Local delivery

The six scenario components, native persistence adapter, Studio API range
and SDK package changes are implemented. The [host guide](ecs-scenarios.md)
shows how to run a plan and register the component schemas.
Consult the [handoff](agent-handoffs/ecs-scenarios-e92.md) before integrating
the independent settlement work. Native Studio 5 and release verification
remain with the integrator.

## Studio 5.0 integration

Combine E9.2 with Studio 4.x and 5.0 support from 1aca9d7. Verify the
published 78c8b66094 pin and the 5.0 candidate separately. The candidate
uses concrete systems, while the pinned test host still inherits a virtual
module. Adapt the test fixture without introducing parallel scenario state.
Validate the six header hashes, native replay and sandbox on both APIs.
