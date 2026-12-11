#pragma once

// JSON scenario format (schema 1) for aiverse::lib::process.
//
// The schema matches the synthetic process scenarios already used by the
// Hospital SDK: {"horizonMs", "pools":[{"id","capacity","calendar"}],
// "jobs":[{"id","arrivalMs","steps","retainedPools","priority"}]}.
// Times are integers in one caller-chosen unit; the "Ms" suffix is kept for
// compatibility. Unknown fields, non-integers and out-of-range values are
// rejected with std::invalid_argument. Hosts own roles, sources and storage.

#include <aiverse/simulation/process.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace aiverse::simulation::scenario_json {

using json = nlohmann::ordered_json;
namespace P = aiverse::lib::process;

inline constexpr int schema = 1;

namespace detail {

inline void require(bool valid, const char* message) {
    if (!valid) throw std::invalid_argument(message);
}

inline void keys(const json& obj, std::initializer_list<const char*> allowed) {
    require(obj.is_object(), "Expected scenario object");
    for (const auto& [key, value] : obj.items()) {
        (void)value;
        require(std::any_of(allowed.begin(), allowed.end(), [&](const char* k) { return key == k; }),
                "Unknown scenario field; only synthetic numeric inputs are accepted");
    }
}

inline std::int64_t number(const json& obj, const char* key, std::int64_t lo, std::int64_t hi) {
    require(obj.contains(key), "Missing scenario field");
    const auto& v = obj.at(key);
    require(v.is_number_integer(), "Expected an integer");
    if (v.is_number_unsigned()) {
        const auto u = v.get<std::uint64_t>();
        require(u <= static_cast<std::uint64_t>(hi) && static_cast<std::int64_t>(u) >= lo,
                "Integer outside scenario limits");
        return static_cast<std::int64_t>(u);
    }
    const auto n = v.get<std::int64_t>();
    require(n >= lo && n <= hi, "Integer outside scenario limits");
    return n;
}

inline std::vector<P::Id> pool_list(const json& obj, const char* field) {
    std::vector<P::Id> out;
    if (!obj.contains(field)) return out;
    const auto& list = obj.at(field);
    require(list.is_array() && list.size() <= 16, "Expected up to 16 pool IDs");
    for (const auto& value : list) {
        require(value.is_number_integer(), "Expected an integer pool ID");
        const auto id = value.is_number_unsigned() ? static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                         value.get<std::uint64_t>(), 1ull << 40))
                                                   : value.get<std::int64_t>();
        require(id >= 1 && id <= 2147483647, "Invalid pool ID");
        out.push_back(P::Id(id));
    }
    std::sort(out.begin(), out.end());
    require(std::adjacent_find(out.begin(), out.end()) == out.end(), "Duplicate pool ID");
    return out;
}

} // namespace detail

// Parses JSON text and rejects duplicate keys in any object, so a scenario
// cannot silently carry two different values for one field.
[[nodiscard]] inline json parse_text(std::string_view text) {
    std::vector<std::set<std::string>> open;
    const json::parser_callback_t strict = [&](int, json::parse_event_t event, json& parsed) {
        if (event == json::parse_event_t::object_start) open.emplace_back();
        else if (event == json::parse_event_t::object_end) open.pop_back();
        else if (event == json::parse_event_t::key)
            detail::require(open.back().insert(parsed.get<std::string>()).second, "Duplicate scenario field");
        return true;
    };
    try {
        return json::parse(text.begin(), text.end(), strict);
    } catch (const json::parse_error&) {
        throw std::invalid_argument("Malformed scenario JSON");
    }
}

[[nodiscard]] inline P::Scenario parse(const json& doc) {
    using namespace detail;
    keys(doc, {"horizonMs", "pools", "jobs"});
    P::Scenario out{number(doc, "horizonMs", 1, P::maxTime), {}, {}};
    require(doc.contains("pools") && doc["pools"].is_array() && doc["pools"].size() <= 128,
            "Expected up to 128 resource pools");
    require(doc.contains("jobs") && doc["jobs"].is_array() && doc["jobs"].size() <= 5000,
            "Expected up to 5000 synthetic jobs");
    std::size_t steps = 0;
    for (const auto& pool : doc["pools"]) {
        keys(pool, {"id", "capacity", "calendar"});
        P::Pool p{P::Id(number(pool, "id", 1, 2147483647)),
                  std::uint32_t(number(pool, "capacity", 1, 4096)), {}};
        if (pool.contains("calendar")) {
            const auto& changes = pool["calendar"];
            require(changes.is_array() && changes.size() <= 1024, "Invalid resource calendar");
            steps += changes.size();
            require(steps <= 100000, "Scenario calendar budget");
            for (const auto& change : changes) {
                keys(change, {"atMs", "capacity"});
                p.calendar.push_back({number(change, "atMs", 0, out.horizon - 1),
                                      std::uint32_t(number(change, "capacity", 0, p.capacity))});
            }
        }
        out.pools.push_back(std::move(p));
    }
    for (const auto& job : doc["jobs"]) {
        keys(job, {"id", "arrivalMs", "steps", "retainedPools", "priority"});
        P::Job j{P::Id(number(job, "id", 1, 2147483647)), number(job, "arrivalMs", 0, out.horizon - 1),
                 {}, pool_list(job, "retainedPools"),
                 std::uint32_t(job.contains("priority") ? number(job, "priority", 0, 100) : 0)};
        require(job.contains("steps") && job["steps"].is_array() && job["steps"].size() <= 128,
                "Expected up to 128 steps per job");
        steps += job["steps"].size() + j.retainedPools.size();
        require(steps <= 100000, "Scenario step budget");
        for (const auto& step : job["steps"]) {
            keys(step, {"pool", "durationMs", "jitterMs", "additionalPools", "sampleKey"});
            auto extra = pool_list(step, "additionalPools");
            steps += extra.size();
            require(steps <= 100000, "Scenario claim budget");
            j.steps.push_back({P::Id(number(step, "pool", 1, 2147483647)),
                               number(step, "durationMs", 1, P::maxTime),
                               step.contains("jitterMs") ? number(step, "jitterMs", 0, P::maxTime) : 0,
                               std::move(extra),
                               std::uint32_t(step.contains("sampleKey")
                                                 ? number(step, "sampleKey", 1, 2147483647) : 0)});
        }
        out.jobs.push_back(std::move(j));
    }
    P::validate(out);
    return out;
}

[[nodiscard]] inline json summary(const P::Result& r, P::Time horizon) {
    json pools = json::array();
    for (const auto& p : r.pools) {
        json row = {{"id", p.id},
                    {"capacity", p.capacity},
                    {"busyMs", p.busyTime},
                    {"utilizationPermille", p.busyTime * 1000 / (horizon * p.capacity)},
                    {"maxQueue", p.maxQueue},
                    {"queuedAtEnd", p.queuedAtEnd},
                    {"inServiceAtEnd", p.inServiceAtEnd},
                    {"occupiedAtEnd", p.inServiceAtEnd},
                    {"availableSlotMs", p.availableSlotTime},
                    {"overCapacitySlotMs", p.overCapacitySlotTime},
                    {"availableAtEnd", p.availableAtEnd}};
        if (p.availableSlotTime)
            row["scheduledUtilizationPermille"] =
                (p.busyTime - p.overCapacitySlotTime) * 1000 / p.availableSlotTime;
        pools.push_back(std::move(row));
    }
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
    json priorities = json::array();
    for (const auto& [priority, g] : groups)
        priorities.push_back({{"priority", priority}, {"count", g.count}, {"completed", g.completed},
                              {"queued", g.queued}, {"inService", g.inService},
                              {"meanObservedWaitMs", g.wait / g.count}});
    return {{"completed", r.completed},
            {"queued", r.queued},
            {"inService", r.inService},
            {"meanObservedWaitMs", r.meanObservedWait},
            {"pools", std::move(pools)},
            {"priorityGroups", std::move(priorities)}};
}

// One run of a scenario with a seed. Output is deterministic for equal input.
[[nodiscard]] inline json run(const json& scenario, std::uint64_t seed = 1) {
    const auto s = parse(scenario);
    return {{"schema", schema}, {"synthetic", true}, {"horizonMs", s.horizon},
            {"result", summary(P::run(s, seed), s.horizon)}};
}

// Paired comparison of two plans over the same arrivals with matched seeds.
[[nodiscard]] inline json compare(const json& baseline, const json& variant,
                                  std::uint32_t repeats, std::uint64_t seed = 1) {
    detail::require(repeats >= 1 && repeats <= 100, "Expected 1 to 100 repeats");
    const auto b = parse(baseline), v = parse(variant);
    const auto c = P::compare(b, v, repeats, seed);
    json runs = json::array();
    for (const auto& r : c.runs)
        runs.push_back({{"seed", std::to_string(r.seed)},
                        {"baselineWaitMs", r.baselineWait},
                        {"variantWaitMs", r.variantWait},
                        {"baselineCompleted", r.baselineCompleted},
                        {"variantCompleted", r.variantCompleted}});
    const auto first = c.runs.front().seed;
    return {{"schema", schema},
            {"synthetic", true},
            {"horizonMs", b.horizon},
            {"repeats", repeats},
            {"meanWaitDeltaMs", c.meanWaitDelta},
            {"p05WaitDeltaMs", c.p05WaitDelta},
            {"p95WaitDeltaMs", c.p95WaitDelta},
            {"meanCompletedDelta", c.meanCompletedDelta},
            {"runs", std::move(runs)},
            {"sampleSeed", std::to_string(first)},
            {"sampleBaseline", summary(P::run(b, first), b.horizon)},
            {"sampleVariant", summary(P::run(v, first), v.horizon)}};
}

} // namespace aiverse::simulation::scenario_json
