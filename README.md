# AIVERSE Simulation SDK

This standalone C++20 prototype models a single university help desk. It has no
AIVERSE Engine or Studio integration yet. Its first classroom question is how
long students wait when appointments overlap.

## Run locally

Use CMake 3.20 or newer and a C++20 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

The example visits start arriving at minutes 0, 2, 4 and 15. Service takes
5, 4, 3 and 2 minutes respectively. Expected output:

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

Try moving the third arrival from minute 4 to minute 9. Predict which waits
will change before rerunning the example.

## Library contract

Link the header-only target `Aiverse::Simulation` with CMake's
`add_subdirectory` and include `<aiverse/simulation/campus.hpp>`.
The function `aiverse::simulation::campus::simulate` takes a span of visits.
Each visit specifies arrival and service duration in whole minutes from opening.
One staff member serves students in order, preserving input order for ties.
There are no breaks or interruptions. Wait excludes service time.

Arrivals must be nonnegative and nondecreasing. Durations must be positive.
Invalid values raise `std::invalid_argument`. Departure beyond the signed
64-bit minute range raises `std::overflow_error`. An empty day returns an
empty list of waits and zero summary values.

## Aggregate aisle occupancy fixture

Run `./build/aisle_demo` to print [the sample CSV](examples/aisle_load.csv).
The independent header `<aiverse/simulation/aisle_load.hpp>` provides
`aiverse::simulation::aisle_load::at(minute)` and `write_csv(stream, minutes)`.
Each row records four synthetic counts from 0 to 10 inclusive, starting at minute 0.
The fixture repeats every 24 minutes. Use A for a gradual rise and fall, B for
a constant baseline, C for a four-minute surge and D for alternating loads.
The counts are generated directly with no individual entities or movement.
These artificial patterns test forecast behavior, not real warehouse accuracy.
