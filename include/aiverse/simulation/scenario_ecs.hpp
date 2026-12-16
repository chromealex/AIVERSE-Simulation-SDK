#pragma once

#include <aiverselib/process/ProcessSimulation.h>
#include <engine/core/ECS.h>
#include <utility>

namespace aiverse::simulation::scenario {

namespace P = aiverse::lib::process;

// Entity links preserve the author's order even after pool compaction.
// The discrete-event solver owns only transient work for one evaluation.
struct PlanEntities {
    P::Time horizon;
    std::vector<Entity> pools;
    std::vector<Entity> jobs;
};
struct PoolSpec { Entity plan; P::Pool value; };
struct JobSpec { Entity plan; P::Job value; };

[[nodiscard]] inline Entity install(World& world, P::Scenario input) {
    P::validate(input);
    PlanEntities plan{input.horizon, {}, {}};
    plan.pools.reserve(input.pools.size());
    plan.jobs.reserve(input.jobs.size());
    const Entity id = world.create();
    for (auto& pool : input.pools) {
        plan.pools.push_back(world.create());
        world.add<PoolSpec>(plan.pools.back(), id, std::move(pool));
    }
    for (auto& job : input.jobs) {
        plan.jobs.push_back(world.create());
        world.add<JobSpec>(plan.jobs.back(), id, std::move(job));
    }
    world.add<PlanEntities>(id, std::move(plan));
    return id;
}

[[nodiscard]] inline P::Scenario snapshot(const World& world, Entity id) {
    const auto* plan = world.tryGetConst<PlanEntities>(id);
    if (!plan) throw std::invalid_argument("Unknown process scenario");
    P::Scenario out{plan->horizon, {}, {}};
    out.pools.reserve(plan->pools.size());
    out.jobs.reserve(plan->jobs.size());
    for (const Entity e : plan->pools) {
        const auto* spec = world.tryGetConst<PoolSpec>(e);
        if (!spec || spec->plan != id) throw std::invalid_argument("Invalid scenario pool");
        out.pools.push_back(spec->value);
    }
    for (const Entity e : plan->jobs) {
        const auto* spec = world.tryGetConst<JobSpec>(e);
        if (!spec || spec->plan != id) throw std::invalid_argument("Invalid scenario job");
        out.jobs.push_back(spec->value);
    }
    return out;
}

[[nodiscard]] inline P::Result run(const World& world, Entity id, std::uint64_t seed) {
    return P::run(snapshot(world, id), seed);
}

[[nodiscard]] inline P::Comparison compare(const World& world, Entity baseline, Entity variant,
                                            std::uint32_t repeats, std::uint64_t seed) {
    return P::compare(snapshot(world, baseline), snapshot(world, variant), repeats, seed);
}

// Remove only owned children. A recycled entity or a foreign link is never followed.
inline void erase(World& world, Entity id) {
    const auto* plan = world.tryGetConst<PlanEntities>(id);
    if (!plan) return;
    const auto links = *plan;
    for (const Entity e : links.pools)
        if (const auto* p = world.tryGetConst<PoolSpec>(e); p && p->plan == id) world.destroy(e);
    for (const Entity e : links.jobs)
        if (const auto* j = world.tryGetConst<JobSpec>(e); j && j->plan == id) world.destroy(e);
    world.destroy(id);
}

} // namespace aiverse::simulation::scenario
