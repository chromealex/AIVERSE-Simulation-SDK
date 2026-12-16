#pragma once

#include <algorithm>
#include <engine/core/ECS.h>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace aiverse::simulation::campus {

using Minute = std::int64_t;

struct Visit {
    Minute arrival;
    Minute duration;
};

struct Report {
    std::vector<Minute> waits;
    double mean_wait = 0;
    Minute longest_wait = 0;
    Minute last_departure = 0;
};

// A visit is one ordered input. Reports never drive the next arrival.
struct Desk {
    Minute previous_arrival = 0;
    Minute last_departure = 0;
};

[[nodiscard]] inline Entity open(World& world) {
    const Entity desk = world.create();
    world.add<Desk>(desk);
    return desk;
}

[[nodiscard]] inline Minute serve(World& world, Entity desk, Visit visit) {
    const auto* state = world.tryGetConst<Desk>(desk);
    if (!state) throw std::invalid_argument("Unknown help desk");
    if (visit.arrival < state->previous_arrival || visit.duration <= 0)
        throw std::invalid_argument("Expected ordered nonnegative arrivals and positive durations");
    const Minute start = std::max(visit.arrival, state->last_departure);
    if (visit.duration > std::numeric_limits<Minute>::max() - start)
        throw std::overflow_error("Departure exceeds the supported time range");
    world.get<Desk>(desk) = {visit.arrival, start + visit.duration};
    return start - visit.arrival;
}

// One desk, initially idle. Input order breaks ties between simultaneous arrivals.
[[nodiscard]] inline Report simulate(std::span<const Visit> visits) {
    World world;
    const auto desk = open(world);
    Report report;
    report.waits.reserve(visits.size());
    long double total_wait = 0;
    for (const Visit visit : visits) {
        const Minute wait = serve(world, desk, visit);
        report.waits.push_back(wait);
        total_wait += wait;
        report.longest_wait = std::max(report.longest_wait, wait);
    }
    report.last_departure = world.get<Desk>(desk).last_departure;
    if (!visits.empty()) report.mean_wait = static_cast<double>(total_wait / visits.size());
    return report;
}

} // namespace aiverse::simulation::campus
