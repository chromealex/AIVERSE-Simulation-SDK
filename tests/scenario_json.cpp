#include <aiverse/simulation/scenario_json.hpp>
#include <iostream>

namespace sj = aiverse::simulation::scenario_json;
using sj::json;

namespace {

bool rejects(auto&& call) {
    try { (void)call(); } catch (const std::invalid_argument&) { return true; }
    return false;
}

} // namespace

int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* message) {
        if (!ok) { std::cerr << message << '\n'; ++failures; }
    };

    // The same expectations as the Hospital SDK's native scenario test.
    const auto scenario = sj::parse_text(R"({"horizonMs":20,"pools":[{"id":1,"capacity":1}],"jobs":[
        {"id":1,"arrivalMs":0,"steps":[{"pool":1,"durationMs":5}]},
        {"id":2,"arrivalMs":0,"steps":[{"pool":1,"durationMs":5}]},
        {"id":3,"arrivalMs":0,"steps":[{"pool":1,"durationMs":5}]}]})");
    const auto r = sj::run(scenario);
    check(r["schema"] == 1 && r["synthetic"] == true, "Envelope");
    check(r["result"]["completed"] == 3 && r["result"]["meanObservedWaitMs"] == 5, "Single pool waits");
    check(r["result"]["pools"][0]["busyMs"] == 15, "Busy time");
    check(r["result"]["pools"][0]["utilizationPermille"] == 750, "Utilization");

    auto variant = scenario;
    variant["pools"][0]["capacity"] = 3;
    const auto c = sj::compare(scenario, variant, 10, 7);
    check(c == sj::compare(scenario, variant, 10, 7), "Comparison is deterministic");
    check(c["meanWaitDeltaMs"] == -5 && c["p05WaitDeltaMs"] == -5 && c["p95WaitDeltaMs"] == -5, "Paired deltas");
    check(c["sampleVariant"]["completed"] == 3 && c["sampleVariant"]["meanObservedWaitMs"] == 0, "Sample variant");
    check(c["runs"].size() == 10 && c["runs"][0]["seed"].is_string(), "Run seeds as strings");

    const auto multi = sj::parse_text(R"({"horizonMs":40,"pools":[{"id":1,"capacity":1},{"id":2,"capacity":1},
        {"id":3,"capacity":1},{"id":4,"capacity":1}],"jobs":[
        {"id":1,"arrivalMs":0,"retainedPools":[4],"steps":[{"pool":1,"durationMs":2},{"pool":2,"durationMs":4,"additionalPools":[3]},{"pool":1,"durationMs":3}]},
        {"id":2,"arrivalMs":1,"retainedPools":[4],"steps":[{"pool":1,"durationMs":2},{"pool":2,"durationMs":4,"additionalPools":[3]},{"pool":1,"durationMs":3}]},
        {"id":3,"arrivalMs":0,"steps":[{"pool":2,"durationMs":10}]}]})");
    const auto held = sj::run(multi)["result"];
    check(held["completed"] == 3 && held["meanObservedWaitMs"] == 8, "Bundles and leases");
    check(held["pools"][3]["busyMs"] == 26 && held["pools"][3]["occupiedAtEnd"] == 0, "Retained lease time");
    auto clipped = multi;
    clipped["horizonMs"] = 5;
    const auto censored = sj::run(clipped)["result"];
    check(censored["pools"][3]["busyMs"] == 5 && censored["pools"][3]["occupiedAtEnd"] == 1, "Horizon clipping");

    const auto calendar = sj::parse_text(R"({"horizonMs":30,"pools":[{"id":1,"capacity":2,
        "calendar":[{"atMs":0,"capacity":1},{"atMs":10,"capacity":2}]}],"jobs":[
        {"id":1,"arrivalMs":0,"priority":0,"steps":[{"pool":1,"durationMs":10}]},
        {"id":2,"arrivalMs":0,"priority":5,"steps":[{"pool":1,"durationMs":10}]}]})");
    const auto cal = sj::run(calendar)["result"];
    check(cal["priorityGroups"].size() == 2 && cal["priorityGroups"][1]["meanObservedWaitMs"] == 0,
          "Higher priority starts first under the reduced calendar");
    check(cal["priorityGroups"][0]["meanObservedWaitMs"] == 10, "Lower priority waits for the calendar");

    check(rejects([] { return sj::parse_text(R"({"horizonMs":1,"horizonMs":2})"); }), "Duplicate key");
    check(rejects([] { return sj::parse_text("{"); }), "Malformed JSON");
    check(rejects([&] { auto s = scenario; s["patientName"] = "x"; return sj::parse(s); }), "Unknown field");
    check(rejects([&] { auto s = scenario; s["horizonMs"] = 2.5; return sj::parse(s); }), "Fraction");
    check(rejects([&] { auto s = scenario; s["horizonMs"] = -1; return sj::parse(s); }), "Negative horizon");
    check(rejects([&] { auto s = scenario; s["jobs"][0]["steps"][0]["pool"] = 9; return sj::parse(s); }),
          "Unknown pool");
    check(rejects([&] { auto s = scenario; s["pools"][0]["capacity"] = 18446744073709551615ull; return sj::parse(s); }),
          "Huge unsigned capacity");
    check(rejects([&] { return sj::compare(scenario, variant, 0); }), "Zero repeats");
    check(rejects([&] { return sj::compare(scenario, variant, 101); }), "Too many repeats");
    return failures != 0;
}
