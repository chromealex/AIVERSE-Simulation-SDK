#pragma once

// Process scenario format (schema 1), independent of any JSON library.
//
// One implementation of scenario parsing and reporting for every host. A host
// plugs in its own JSON type through an adapter (see json_nlohmann.hpp and
// json_aiverse.hpp), so a plugin built on the engine keeps the engine's JSON
// and a standalone tool can use nlohmann/json.
//
// Schema: {"horizonMs", "pools":[{"id","capacity","calendar":[{"atMs","capacity"}]}],
// "jobs":[{"id","arrivalMs","priority","retainedPools":[id],
//          "steps":[{"pool","durationMs","jitterMs","additionalPools":[id],"sampleKey"}]}]}.
// Times are integers in one caller-chosen unit; the "Ms" suffix is kept for
// compatibility with the Hospital SDK. Invalid input throws
// std::invalid_argument with a stable message.
//
// Adapter requirements (all static):
//   using value = <JSON type>;
//   bool is_object(const value&), is_array(const value&), has(const value&, const char*);
//   const value& get(const value&, const char* key);   // a null value when missing
//   std::size_t size(const value&);
//   template<class F> void each_key(const value&, F);  // F(const std::string&), duplicates included
//   template<class F> void each_item(const value&, F); // F(const value&)
//   Integer integer(const value&, std::int64_t& out);  // whole decimal literal only
//   value object(); value array(); value number(std::int64_t); value boolean(bool);
//   value string(std::string); void set(value&, const char*, value); void push(value&, value);

#include <aiverse/simulation/scenario_ecs.hpp>
#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::simulation::scenario {

inline constexpr int schema = 1;

enum class Integer { not_a_number, ok, malformed };

inline void require(bool valid, const char* message) {
    if (!valid) throw std::invalid_argument(message);
}

template <class A>
void keys(const typename A::value& obj, std::initializer_list<const char*> allowed) {
    require(A::is_object(obj), "Expected scenario object");
    std::set<std::string> seen;
    A::each_key(obj, [&](const std::string& key) {
        require(seen.insert(key).second, "Duplicate scenario field");
        require(std::any_of(allowed.begin(), allowed.end(), [&](const char* k) { return key == k; }),
                "Unknown scenario field; only synthetic numeric inputs are accepted");
    });
}

template <class A>
std::int64_t number(const typename A::value& obj, const char* key, std::int64_t lo, std::int64_t hi) {
    std::int64_t n = 0;
    const auto status = A::integer(A::get(obj, key), n);
    require(status != Integer::not_a_number, "Expected an integer");
    require(status == Integer::ok && n >= lo && n <= hi, "Integer outside scenario limits");
    return n;
}

template <class A>
std::vector<P::Id> pool_list(const typename A::value& obj, const char* field) {
    std::vector<P::Id> out;
    if (!A::has(obj, field)) return out;
    const auto& list = A::get(obj, field);
    require(A::is_array(list) && A::size(list) <= 16, "Expected up to 16 pool IDs");
    A::each_item(list, [&](const typename A::value& value) {
        std::int64_t id = 0;
        const auto status = A::integer(value, id);
        require(status != Integer::not_a_number, "Expected an integer pool ID");
        require(status == Integer::ok && id >= 1 && id <= 2147483647, "Invalid pool ID");
        out.push_back(P::Id(id));
    });
    std::sort(out.begin(), out.end());
    require(std::adjacent_find(out.begin(), out.end()) == out.end(), "Duplicate pool ID");
    return out;
}

template <class A>
P::Scenario parse(const typename A::value& doc) {
    using V = typename A::value;
    keys<A>(doc, {"horizonMs", "pools", "jobs"});
    P::Scenario out{number<A>(doc, "horizonMs", 1, P::maxTime), {}, {}};
    const auto& pools = A::get(doc, "pools");
    const auto& jobs = A::get(doc, "jobs");
    require(A::is_array(pools) && A::size(pools) <= 128, "Expected up to 128 resource pools");
    require(A::is_array(jobs) && A::size(jobs) <= 5000, "Expected up to 5000 synthetic jobs");
    std::size_t steps = 0;
    A::each_item(pools, [&](const V& pool) {
        keys<A>(pool, {"id", "capacity", "calendar"});
        P::Pool p{P::Id(number<A>(pool, "id", 1, 2147483647)),
                  std::uint32_t(number<A>(pool, "capacity", 1, 4096)), {}};
        if (A::has(pool, "calendar")) {
            const auto& changes = A::get(pool, "calendar");
            require(A::is_array(changes) && A::size(changes) <= 1024, "Invalid resource calendar");
            steps += A::size(changes);
            require(steps <= 100000, "Scenario calendar budget");
            A::each_item(changes, [&](const V& change) {
                keys<A>(change, {"atMs", "capacity"});
                p.calendar.push_back({number<A>(change, "atMs", 0, out.horizon - 1),
                                      std::uint32_t(number<A>(change, "capacity", 0, p.capacity))});
            });
        }
        out.pools.push_back(std::move(p));
    });
    A::each_item(jobs, [&](const V& job) {
        keys<A>(job, {"id", "arrivalMs", "steps", "retainedPools", "priority"});
        P::Job j{P::Id(number<A>(job, "id", 1, 2147483647)), number<A>(job, "arrivalMs", 0, out.horizon - 1),
                 {}, pool_list<A>(job, "retainedPools"),
                 std::uint32_t(A::has(job, "priority") ? number<A>(job, "priority", 0, 100) : 0)};
        const auto& list = A::get(job, "steps");
        require(A::is_array(list) && A::size(list) <= 128, "Expected up to 128 steps per job");
        steps += A::size(list) + j.retainedPools.size();
        require(steps <= 100000, "Scenario step budget");
        A::each_item(list, [&](const V& step) {
            keys<A>(step, {"pool", "durationMs", "jitterMs", "additionalPools", "sampleKey"});
            auto extra = pool_list<A>(step, "additionalPools");
            steps += extra.size();
            require(steps <= 100000, "Scenario claim budget");
            j.steps.push_back({P::Id(number<A>(step, "pool", 1, 2147483647)),
                               number<A>(step, "durationMs", 1, P::maxTime),
                               A::has(step, "jitterMs") ? number<A>(step, "jitterMs", 0, P::maxTime) : 0,
                               std::move(extra),
                               std::uint32_t(A::has(step, "sampleKey")
                                                 ? number<A>(step, "sampleKey", 1, 2147483647) : 0)});
        });
        out.jobs.push_back(std::move(j));
    });
    P::validate(out);
    return out;
}

template <class A>
typename A::value summary(const P::Result& r, P::Time horizon) {
    using V = typename A::value;
    const auto n = [](std::int64_t v) { return A::number(v); };
    V pools = A::array();
    for (const auto& p : r.pools) {
        V row = A::object();
        A::set(row, "id", n(p.id));
        A::set(row, "capacity", n(p.capacity));
        A::set(row, "busyMs", n(p.busyTime));
        A::set(row, "utilizationPermille", n(p.busyTime * 1000 / (horizon * p.capacity)));
        A::set(row, "maxQueue", n(p.maxQueue));
        A::set(row, "queuedAtEnd", n(p.queuedAtEnd));
        A::set(row, "inServiceAtEnd", n(p.inServiceAtEnd));
        A::set(row, "occupiedAtEnd", n(p.inServiceAtEnd));
        A::set(row, "availableSlotMs", n(p.availableSlotTime));
        A::set(row, "overCapacitySlotMs", n(p.overCapacitySlotTime));
        A::set(row, "availableAtEnd", n(p.availableAtEnd));
        if (p.availableSlotTime)
            A::set(row, "scheduledUtilizationPermille",
                   n((p.busyTime - p.overCapacitySlotTime) * 1000 / p.availableSlotTime));
        A::push(pools, std::move(row));
    }
    V out = A::object();
    A::set(out, "completed", n(r.completed));
    A::set(out, "queued", n(r.queued));
    A::set(out, "inService", n(r.inService));
    A::set(out, "meanObservedWaitMs", n(r.meanObservedWait));
    A::set(out, "pools", std::move(pools));
    struct Group { std::int64_t count = 0, completed = 0, queued = 0, inService = 0; P::Time wait = 0; };
    std::map<std::uint32_t, Group> groups;
    for (const auto& job : r.jobs) {
        auto& g = groups[job.priority];
        ++g.count;
        g.wait += job.observedWait;
        if (job.state == P::State::completed) ++g.completed;
        else if (job.state == P::State::queued) ++g.queued;
        else ++g.inService;
    }
    V priorities = A::array();
    for (const auto& [priority, g] : groups) {
        V row = A::object();
        A::set(row, "priority", n(priority));
        A::set(row, "count", n(g.count));
        A::set(row, "completed", n(g.completed));
        A::set(row, "queued", n(g.queued));
        A::set(row, "inService", n(g.inService));
        A::set(row, "meanObservedWaitMs", n(g.wait / g.count));
        A::push(priorities, std::move(row));
    }
    A::set(out, "priorityGroups", std::move(priorities));
    return out;
}

// Appends "horizonMs" and "result" for one seeded run to a host's report object.
// Overloads take either JSON or an already parsed scenario, so a host can keep
// its own validation order.
template <class A>
void write_run(typename A::value& out, const P::Scenario& s, std::uint64_t seed) {
    A::set(out, "horizonMs", A::number(s.horizon));
    World world;
    const auto id = install(world, s);
    A::set(out, "result", summary<A>(run(world, id, seed), s.horizon));
}

template <class A>
void write_run(typename A::value& out, const typename A::value& scenario, std::uint64_t seed) {
    write_run<A>(out, parse<A>(scenario), seed);
}

// Appends a paired comparison (matched seeds, same arrivals) to a host's report object.
// Callers bound repeats; the engine caps the total work.
template <class A>
void write_compare(typename A::value& out, const P::Scenario& b, const P::Scenario& v,
                   std::uint32_t repeats, std::uint64_t seed) {
    using V = typename A::value;
    World world;
    const auto baseline = install(world, b);
    const auto variant = install(world, v);
    const auto c = compare(world, baseline, variant, repeats, seed);
    V runs = A::array();
    for (const auto& r : c.runs) {
        V row = A::object();
        A::set(row, "seed", A::string(std::to_string(r.seed)));
        A::set(row, "baselineWaitMs", A::number(r.baselineWait));
        A::set(row, "variantWaitMs", A::number(r.variantWait));
        A::set(row, "baselineCompleted", A::number(r.baselineCompleted));
        A::set(row, "variantCompleted", A::number(r.variantCompleted));
        A::push(runs, std::move(row));
    }
    const auto first = c.runs.front().seed;
    A::set(out, "horizonMs", A::number(b.horizon));
    A::set(out, "repeats", A::number(repeats));
    A::set(out, "meanWaitDeltaMs", A::number(c.meanWaitDelta));
    A::set(out, "p05WaitDeltaMs", A::number(c.p05WaitDelta));
    A::set(out, "p95WaitDeltaMs", A::number(c.p95WaitDelta));
    A::set(out, "meanCompletedDelta", A::number(c.meanCompletedDelta));
    A::set(out, "runs", std::move(runs));
    A::set(out, "sampleSeed", A::string(std::to_string(first)));
    A::set(out, "sampleBaseline", summary<A>(run(world, baseline, first), b.horizon));
    A::set(out, "sampleVariant", summary<A>(run(world, variant, first), v.horizon));
}

template <class A>
void write_compare(typename A::value& out, const typename A::value& baseline, const typename A::value& variant,
                   std::uint32_t repeats, std::uint64_t seed) {
    const auto b = parse<A>(baseline), v = parse<A>(variant);
    write_compare<A>(out, b, v, repeats, seed);
}

// Standalone report envelopes.
template <class A>
typename A::value run(const typename A::value& scenario, std::uint64_t seed = 1) {
    auto out = A::object();
    A::set(out, "schema", A::number(schema));
    A::set(out, "synthetic", A::boolean(true));
    write_run<A>(out, scenario, seed);
    return out;
}

template <class A>
typename A::value compare(const typename A::value& baseline, const typename A::value& variant,
                          std::uint32_t repeats, std::uint64_t seed = 1) {
    require(repeats >= 1 && repeats <= 100, "Expected 1 to 100 repeats");
    auto out = A::object();
    A::set(out, "schema", A::number(schema));
    A::set(out, "synthetic", A::boolean(true));
    write_compare<A>(out, baseline, variant, repeats, seed);
    return out;
}

} // namespace aiverse::simulation::scenario
