#pragma once

#include "aisle_load.hpp"
#include <algorithm>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace aiverse::simulation::warehouse {

using aisle_load::Counts;
using aisle_load::capacity;

struct Demand {
    Counts arrivals{};     // Incoming handling requests per minute, by aisle.
    Counts throughput{};   // Maximum requests workers can complete in this minute.
};

struct Minute {
    Counts completed{};
    Counts queued{};       // Requests waiting inside the aisle, capped at capacity.
    Counts upstream{};     // Remaining requests held outside the aisle.
};

// A short, fixed-horizon planning exercise. Rates are aggregate, not identities.
// Each minute: add arrivals, complete available work, then fill waiting spaces.
[[nodiscard]] inline std::vector<Minute> simulate(std::span<const Demand> plan) {
    if (plan.size() < 8 || plan.size() > 60)
        throw std::invalid_argument("Warehouse plans require 8 to 60 minutes");
    Counts outstanding{};
    std::vector<Minute> series;
    series.reserve(plan.size());
    for (const auto& demand : plan) {
        Minute row;
        for (std::size_t i = 0; i < outstanding.size(); ++i) {
            const int incoming = demand.arrivals[i];
            const int rate = demand.throughput[i];
            if (incoming < 0 || rate < 0)
                throw std::invalid_argument("Arrivals and throughput must be nonnegative");
            // The unsigned counterpart fits the sum of two nonnegative ints.
            const auto available = static_cast<unsigned>(outstanding[i]) + static_cast<unsigned>(incoming);
            const auto done = std::min(available, static_cast<unsigned>(rate));
            const auto pending = available - done;
            if (pending > static_cast<unsigned>(std::numeric_limits<int>::max()))
                throw std::overflow_error("Outstanding request count exceeds int range");
            row.completed[i] = static_cast<int>(done);
            outstanding[i] = static_cast<int>(pending);
            row.queued[i] = std::min(capacity, outstanding[i]);
            row.upstream[i] = outstanding[i] - row.queued[i];
        }
        series.push_back(row);
    }
    return series;
}

// The compact CSV intentionally exports only end-of-minute in-aisle queues.
inline void write_csv(std::ostream& out, std::span<const Demand> plan) {
    const auto series = simulate(plan);
    out << "minute,A,B,C,D\n";
    for (std::size_t t = 0; t < series.size(); ++t) {
        out << t;
        for (const auto count : series[t].queued) out << ',' << count;
        out << '\n';
    }
}

} // namespace aiverse::simulation::warehouse
