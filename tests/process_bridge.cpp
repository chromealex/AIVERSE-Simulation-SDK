#include <aiverse/simulation/process.hpp>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace aiverse::simulation;

namespace {

// Waits from the engine solver, in campus input order.
std::vector<campus::Minute> engine_waits(const std::vector<campus::Visit>& visits) {
    const auto result = process::lib::run(process::from_campus(visits));
    std::vector<campus::Minute> waits;
    for (const auto& job : result.jobs) waits.push_back(job.observedWait);
    return waits;
}

} // namespace

int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* message) {
        if (!ok) { std::cerr << message << '\n'; ++failures; }
    };

    const std::vector<campus::Visit> day{{0, 5}, {2, 4}, {4, 3}, {15, 2}};
    check(engine_waits(day) == campus::simulate(day).waits, "README help desk matches engine solver");
    const auto all = process::lib::run(process::from_campus(day));
    check(all.completed == 4 && all.queued == 0 && all.inService == 0, "Every visit completes");

    const std::vector<campus::Visit> ties{{3, 2}, {3, 1}, {3, 4}};
    check(engine_waits(ties) == campus::simulate(ties).waits, "Simultaneous arrivals keep input order");

    // Deterministic pseudo-random days: the campus model is the single-pool,
    // single-slot special case of the engine solver.
    std::uint64_t state = 0x9e3779b97f4a7c15ull;
    auto next = [&](std::uint64_t bound) {
        state = state * 6364136223846793005ull + 1442695040888963407ull;
        return static_cast<campus::Minute>((state >> 33) % bound);
    };
    for (int trial = 0; trial < 200; ++trial) {
        std::vector<campus::Visit> visits;
        campus::Minute arrival = 0;
        const auto count = next(40);
        for (campus::Minute i = 0; i < count; ++i) {
            arrival += next(6);
            visits.push_back({arrival, 1 + next(9)});
        }
        if (engine_waits(visits) != campus::simulate(visits).waits) {
            check(false, "Random day differs from engine solver");
            break;
        }
    }

    bool rejected = false;
    try { (void)process::from_campus(std::vector<campus::Visit>{{0, 0}}); }
    catch (const std::invalid_argument&) { rejected = true; }
    check(rejected, "Zero duration is rejected by the engine validator");
    return failures != 0;
}
