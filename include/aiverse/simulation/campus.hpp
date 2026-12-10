#pragma once

#include <algorithm>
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

// One desk, initially idle. Input order breaks ties between simultaneous arrivals.
[[nodiscard]] inline Report simulate(std::span<const Visit> visits) {
    Report report;
    report.waits.reserve(visits.size());
    Minute previous_arrival = 0;
    long double total_wait = 0;
    for (const Visit visit : visits) {
        if (visit.arrival < previous_arrival || visit.duration <= 0) {
            throw std::invalid_argument("Expected ordered nonnegative arrivals and positive durations");
        }
        const Minute start = std::max(visit.arrival, report.last_departure);
        if (visit.duration > std::numeric_limits<Minute>::max() - start) {
            throw std::overflow_error("Departure exceeds the supported time range");
        }
        const Minute wait = start - visit.arrival;
        report.waits.push_back(wait);
        total_wait += wait;
        report.longest_wait = std::max(report.longest_wait, wait);
        report.last_departure = start + visit.duration;
        previous_arrival = visit.arrival;
    }
    if (!visits.empty()) {
        report.mean_wait = static_cast<double>(total_wait / visits.size());
    }
    return report;
}

} // namespace aiverse::simulation::campus
