# AIVERSE Simulation SDK

A standalone C++20 library for classroom queueing experiments. Compare two
warehouse staffing plans using aggregate request counts, or explore a single
university help desk. No engine installation is needed. There is no native
AIVERSE Studio integration in this repository.

## Run locally

Use CMake 3.20 or newer and a C++20 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

## Warehouse staffing experiment

A 24-minute shift receives a bulk delivery in aisle A. During minutes 4–9,
six requests arrive each minute. Can extra staff prevent the aisle from
filling up? B remains balanced, C pauses service for four minutes and D sees
periodic batches. Run both scenarios after building:

```sh
./build/warehouse_demo > build/baseline.csv
./build/warehouse_demo --extra-staff > build/staffed.csv
```

| Plan | A service limit during delivery | Peak requests outside A | Minutes with requests outside A |
|---|---:|---:|---:|
| [Baseline](examples/warehouse.csv) | 3/min | 8 | 6 |
| [Extra staff](examples/warehouse_staffed.csv) | 5/min | 0 | 0 |

Only the service limit in A changes. These results describe the synthetic
scenario, not measured warehouse performance.

Include `<aiverse/simulation/warehouse.hpp>` and pass 8–60 rows of
`aiverse::simulation::warehouse::Demand` to `simulate`. Each row contains
four arrivals and four service limits in A–D order. Each aisle starts empty.
Each minute the model adds arrivals, completes up to the service limit,
then puts at most ten pending requests inside the aisle. Remaining requests
wait upstream and carry over to the next minute. No requests disappear
when an aisle fills. All counts are aggregate. No individual movement is modeled.

The returned rows expose `completed`, `queued` and `upstream`. Invalid horizons
and negative counts raise `std::invalid_argument`. Pending counts beyond the
range of `int` raise `std::overflow_error`. The two-argument
`write_csv(stream, plan)` validates the whole plan before emitting any rows.
Its Vision-compatible CSV starts at minute 0 with header `minute,A,B,C,D`
and contains only the end-of-minute in-aisle queues (0–10). An aisle reading
10 may have additional requests upstream. The demo prints the upstream
summary on standard error so it stays out of the CSV.

## University help desk

The example visits start arriving at minutes 0, 2, 4 and 15. Service takes
5, 4, 3 and 2 minutes respectively. Expected output:

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

Try moving the third arrival from minute 4 to minute 9. Predict which waits
will change before rerunning the example.

### Help desk library contract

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
