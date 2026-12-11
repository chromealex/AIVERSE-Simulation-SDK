#pragma once

// Process scenarios with nlohmann/json: the format of <aiverse/simulation/scenario.hpp>
// bound to nlohmann::ordered_json, plus strict text parsing.

#include <aiverse/simulation/json_nlohmann.hpp>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace aiverse::simulation::scenario_json {

using json = NlohmannJson::value;
namespace P = aiverse::lib::process;

inline constexpr int schema = scenario::schema;

// Parses JSON text and rejects duplicate keys in any object, so a scenario
// cannot silently carry two different values for one field.
[[nodiscard]] inline json parse_text(std::string_view text) {
    std::vector<std::set<std::string>> open;
    const json::parser_callback_t strict = [&](int, json::parse_event_t event, json& parsed) {
        if (event == json::parse_event_t::object_start) open.emplace_back();
        else if (event == json::parse_event_t::object_end) open.pop_back();
        else if (event == json::parse_event_t::key)
            scenario::require(open.back().insert(parsed.get<std::string>()).second, "Duplicate scenario field");
        return true;
    };
    try {
        return json::parse(text.begin(), text.end(), strict);
    } catch (const json::parse_error&) {
        throw std::invalid_argument("Malformed scenario JSON");
    }
}

[[nodiscard]] inline P::Scenario parse(const json& doc) { return scenario::parse<NlohmannJson>(doc); }

[[nodiscard]] inline json summary(const P::Result& r, P::Time horizon) {
    return scenario::summary<NlohmannJson>(r, horizon);
}

// One run of a scenario with a seed. Output is deterministic for equal input.
[[nodiscard]] inline json run(const json& doc, std::uint64_t seed = 1) {
    return scenario::run<NlohmannJson>(doc, seed);
}

// Paired comparison of two plans over the same arrivals with matched seeds.
[[nodiscard]] inline json compare(const json& baseline, const json& variant, std::uint32_t repeats,
                                  std::uint64_t seed = 1) {
    return scenario::compare<NlohmannJson>(baseline, variant, repeats, seed);
}

} // namespace aiverse::simulation::scenario_json
