#pragma once

// Optional engine host adapter. Requires a full 5.0 checkout and Simulation.
#include <aiverse/simulation/campus.hpp>
#include <aiverse/simulation/warehouse.hpp>
#include <aiverse/simulation/scenario_ecs.hpp>
#include <engine/sim/Simulation.h>
#include <set>

namespace aiverse::simulation::campus {
inline void io(Archive& a, Desk& d) {
    a(d.previous_arrival, d.last_departure);
    if (d.previous_arrival < 0 || d.last_departure < d.previous_arrival ||
        (d.last_departure != 0 && d.last_departure == d.previous_arrival)) a.fail();
}
}

namespace aiverse::simulation::warehouse {
inline void io(Archive& a, Warehouse& w) {
    for (auto& e : w.aisles) a(e);
    auto elapsed = static_cast<std::uint32_t>(w.elapsed);
    a(elapsed);
    if (!a.writing()) w.elapsed = elapsed;
    if (w.elapsed > 60) a.fail();
}
inline void io(Archive& a, Aisle& aisle) {
    auto column = static_cast<std::uint32_t>(aisle.column);
    a(aisle.warehouse, column, aisle.outstanding);
    if (!a.writing()) aisle.column = column;
    if (aisle.column >= Counts{}.size() || aisle.outstanding < 0) a.fail();
}
}

namespace aiverse::simulation::scenario {
namespace persistence {
template<class T, class Transfer>
void sequence(Archive& a, std::vector<T>& values, std::size_t limit, std::size_t width, Transfer transfer) {
    if (a.writing() && values.size() > limit) { a.fail(); return; }
    const auto count = a.count(values.size(), width);
    if (!a.ok() || count > limit) { a.fail(); return; }
    if (!a.writing()) values.resize(count);
    for (auto& value : values) {
        transfer(value);
        if (!a.ok()) return;
    }
}
inline void ids(Archive& a, std::vector<P::Id>& values) {
    sequence(a, values, 16, 4, [&](auto& id) { a(id); });
}
} // namespace persistence

inline void io(Archive& a, PlanEntities& plan) {
    a(plan.horizon);
    persistence::sequence(a, plan.pools, 4096, 8, [&](Entity& e) { a(e); });
    persistence::sequence(a, plan.jobs, 100000, 8, [&](Entity& e) { a(e); });
}
inline void io(Archive& a, PoolSpec& p) {
    a(p.plan, p.value.id, p.value.capacity);
    persistence::sequence(a, p.value.calendar, 1024, 12, [&](auto& change) { a(change.at, change.capacity); });
}
inline void io(Archive& a, JobSpec& j) {
    a(j.plan, j.value.id, j.value.arrival, j.value.priority);
    persistence::ids(a, j.value.retainedPools);
    persistence::sequence(a, j.value.steps, 1024, 28, [&](auto& step) {
        a(step.pool, step.duration, step.jitter, step.sampleKey);
        persistence::ids(a, step.additionalPools);
    });
}
} // namespace aiverse::simulation::scenario

namespace aiverse::simulation::native {

// Install once in GameModule::setup. Entity handles survive a load through
// the engine allocator. Validate cross-entity references on the staged World.
inline void register_scenarios(Simulation& sim) {
    sim.registerPersistentComponent<campus::Desk>("simulation-sdk.desk", 1);
    sim.registerPersistentComponent<warehouse::Warehouse>("simulation-sdk.warehouse", 1);
    sim.registerPersistentComponent<warehouse::Aisle>("simulation-sdk.aisle", 1);
    sim.registerPersistentComponent<scenario::PlanEntities>("simulation-sdk.plan", 1);
    sim.registerPersistentComponent<scenario::PoolSpec>("simulation-sdk.pool", 1);
    sim.registerPersistentComponent<scenario::JobSpec>("simulation-sdk.job", 1);
    sim.addPersistentLoadValidator("simulation-sdk.scenarios", [](const World& world, std::string& error) {
        bool valid = true;
        // Every root and child is created on its own entity. Reject aliases
        // before copying any nested calendars or job steps from a saved plan.
        std::set<std::uint32_t> owned;
        auto claim = [&](Entity e) { return e.valid() && owned.insert(e.index).second; };
        world.eachExistingConst<campus::Desk>([&](Entity id, const auto&) {
            if (!claim(id)) valid = false;
        });
        std::size_t aisles = 0, pools = 0, jobs = 0;
        world.eachExistingConst<warehouse::Warehouse>([&](Entity id, const auto& w) {
            if (!claim(id)) valid = false;
            for (std::size_t i = 0; i < w.aisles.size(); ++i) {
                const auto* a = world.tryGetConst<warehouse::Aisle>(w.aisles[i]);
                if (!claim(w.aisles[i]) || !a || a->warehouse != id || a->column != i) valid = false;
                ++aisles;
            }
        });
        try {
            world.eachExistingConst<scenario::PlanEntities>([&](Entity id, const auto& p) {
                if (!valid || !claim(id)) { valid = false; return; }
                for (auto e : p.pools) if (!claim(e)) { valid = false; return; }
                for (auto e : p.jobs) if (!claim(e)) { valid = false; return; }
                scenario::P::validate(scenario::snapshot(world, id));
                pools += p.pools.size();
                jobs += p.jobs.size();
            });
        } catch (const std::invalid_argument&) {
            valid = false;
        }
        if (!valid || aisles != world.countExisting<warehouse::Aisle>() ||
            pools != world.countExisting<scenario::PoolSpec>() || jobs != world.countExisting<scenario::JobSpec>()) {
            error = "Invalid Simulation SDK owner, scenario or entity links";
            return false;
        }
        return true;
    });
}

} // namespace aiverse::simulation::native
