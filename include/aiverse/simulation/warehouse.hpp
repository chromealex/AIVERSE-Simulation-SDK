#pragma once

#include "aisle_load.hpp"
#include <algorithm>
#include <engine/core/ECS.h>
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

struct Warehouse {
    std::array<Entity, 4> aisles{};
    std::size_t elapsed = 0;
};

struct Aisle {
    Entity warehouse;
    std::size_t column;
    int outstanding = 0;
};

[[nodiscard]] inline Entity open(World& world) {
    const Entity id = world.create();
    Warehouse state;
    for (std::size_t i = 0; i < state.aisles.size(); ++i) {
        state.aisles[i] = world.create();
        world.add<Aisle>(state.aisles[i], id, i);
    }
    world.add<Warehouse>(id, state);
    return id;
}

inline void close(World& world, Entity id) {
    const auto* state = world.tryGetConst<Warehouse>(id);
    if (!state) return;
    const auto aisles = state->aisles;
    for (const auto e : aisles)
        if (const auto* a = world.tryGetConst<Aisle>(e); a && a->warehouse == id) world.destroy(e);
    world.destroy(id);
}

// Stage all four columns before committing. A rejected minute advances no aisle.
[[nodiscard]] inline Minute advance(World& world, Entity id, const Demand& demand) {
    const auto* state = world.tryGetConst<Warehouse>(id);
    if (!state || state->elapsed >= 60) throw std::invalid_argument("Invalid warehouse or horizon");
    const auto aisles = state->aisles;
    Minute row;
    for (std::size_t i = 0; i < aisles.size(); ++i) {
        const auto* aisle = world.tryGetConst<Aisle>(aisles[i]);
        if (!aisle || aisle->warehouse != id || aisle->column != i || aisle->outstanding < 0)
            throw std::invalid_argument("Invalid warehouse aisle");
        const int incoming = demand.arrivals[i];
        const int rate = demand.throughput[i];
        if (incoming < 0 || rate < 0)
            throw std::invalid_argument("Arrivals and throughput must be nonnegative");
        const auto available = static_cast<unsigned>(aisle->outstanding) + static_cast<unsigned>(incoming);
        const auto done = std::min(available, static_cast<unsigned>(rate));
        const auto pending = available - done;
        if (pending > static_cast<unsigned>(std::numeric_limits<int>::max()))
            throw std::overflow_error("Outstanding request count exceeds int range");
        row.completed[i] = static_cast<int>(done);
        row.queued[i] = std::min(capacity, static_cast<int>(pending));
        row.upstream[i] = static_cast<int>(pending) - row.queued[i];
    }
    for (std::size_t i = 0; i < aisles.size(); ++i)
        world.get<Aisle>(aisles[i]).outstanding = row.queued[i] + row.upstream[i];
    ++world.get<Warehouse>(id).elapsed;
    return row;
}

[[nodiscard]] inline std::vector<Minute> simulate(std::span<const Demand> plan) {
    if (plan.size() < 8 || plan.size() > 60)
        throw std::invalid_argument("Warehouse plans require 8 to 60 minutes");
    World world;
    const auto id = open(world);
    std::vector<Minute> series;
    series.reserve(plan.size());
    for (const auto& demand : plan) series.push_back(advance(world, id, demand));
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
