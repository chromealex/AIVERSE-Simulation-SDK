// Built only with AIVERSE_ROOT: the engine JSON adapter and the nlohmann
// adapter must produce identical reports and identical errors.
#include <aiverse/simulation/json_aiverse.hpp>
#include <aiverse/simulation/scenario_json.hpp>
#include <iostream>
#include <string>
#include <vector>

namespace sc = aiverse::simulation::scenario;
using aiverse::simulation::AiverseJson;
using aiverse::simulation::NlohmannJson;
namespace sj = aiverse::simulation::scenario_json;

namespace {

template <class F> std::string outcome(F&& f) {
    try { return f(); } catch (const std::invalid_argument& e) { return std::string("error: ") + e.what(); }
}

std::string via_engine(const std::string& text, bool compare) {
    return outcome([&] {
        const auto doc = aiverse::Json::parse(text);
        const auto out = compare ? sc::compare<AiverseJson>(doc["a"], doc["b"], 7, 3)
                                 : sc::run<AiverseJson>(doc, 5);
        return sj::json::parse(out.dump(-1)).dump();
    });
}

std::string via_nlohmann(const std::string& text, bool compare) {
    return outcome([&] {
        const auto doc = sj::parse_text(text);
        const auto out = compare ? sj::compare(doc["a"], doc["b"], 7, 3) : sj::run(doc, 5);
        return out.dump();
    });
}

} // namespace

int main() {
    const std::string base = R"({"horizonMs":40,"pools":[{"id":1,"capacity":1},{"id":2,"capacity":2,
        "calendar":[{"atMs":5,"capacity":1},{"atMs":20,"capacity":2}]},{"id":4,"capacity":1}],"jobs":[
        {"id":1,"arrivalMs":0,"retainedPools":[4],"steps":[{"pool":1,"durationMs":3,"jitterMs":2},
            {"pool":2,"durationMs":6,"additionalPools":[1],"sampleKey":2}]},
        {"id":2,"arrivalMs":1,"priority":7,"steps":[{"pool":2,"durationMs":9,"jitterMs":4}]},
        {"id":3,"arrivalMs":2,"steps":[{"pool":1,"durationMs":4},{"pool":2,"durationMs":30}]}]})";
    const std::vector<std::string> runs{
        base,
        R"({"horizonMs":1,"pools":[],"jobs":[]})",
        R"({"horizonMs":2.5,"pools":[],"jobs":[]})",
        R"({"horizonMs":1e3,"pools":[],"jobs":[]})",
        R"({"horizonMs":"10","pools":[],"jobs":[]})",
        R"({"pools":[],"jobs":[]})",
        R"({"horizonMs":10,"jobs":[]})",
        R"({"horizonMs":10,"pools":[],"jobs":[],"extra":1})",
        R"({"horizonMs":10,"pools":[{"id":1,"capacity":0}],"jobs":[]})",
        R"({"horizonMs":10,"pools":[{"id":1,"capacity":1}],"jobs":[{"id":1,"arrivalMs":0,"retainedPools":[1.5],"steps":[]}]})",
        R"({"horizonMs":10,"pools":[{"id":1,"capacity":1}],"jobs":[{"id":1,"arrivalMs":0,"retainedPools":["x"],"steps":[]}]})",
        R"({"horizonMs":10,"pools":[{"id":1,"capacity":1}],"jobs":[{"id":1,"arrivalMs":0,"retainedPools":[2,2],"steps":[]}]})",
        R"({"horizonMs":10,"pools":[{"id":1,"capacity":1}],"jobs":[{"id":1,"arrivalMs":10,"steps":[]}]})",
        R"({"horizonMs":99999999999999999999,"pools":[],"jobs":[]})",
        R"([1,2])",
    };
    int failures = 0;
    for (const auto& text : runs) {
        const auto a = via_engine(text, false), b = via_nlohmann(text, false);
        if (a != b) { std::cerr << "run differs\n" << text << "\nengine:   " << a << "\nnlohmann: " << b << '\n'; ++failures; }
    }
    const std::vector<std::string> pairs{
        R"({"a":)" + base + R"(,"b":)" + base + "}",
        R"({"a":)" + base + R"(,"b":{"horizonMs":40,"pools":[],"jobs":[]}})",
    };
    for (const auto& text : pairs) {
        const auto a = via_engine(text, true), b = via_nlohmann(text, true);
        if (a != b) { std::cerr << "compare differs\n" << text << "\nengine:   " << a << "\nnlohmann: " << b << '\n'; ++failures; }
    }
    std::cout << runs.size() + pairs.size() << " cases compared\n";
    return failures != 0;
}
