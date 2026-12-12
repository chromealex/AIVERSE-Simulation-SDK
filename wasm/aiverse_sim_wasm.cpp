// WebAssembly entry of the Simulation SDK (Studio plugin stage Q1).
//
// Exposes the same scenario layer as the aiverse-sim CLI to JavaScript, with no second solver:
// the engine's aiverse::lib::process headers pinned by engine.lock.json do the work.
//
//   aiverse_sim_run(scenario_json, seed)                            -> report or error text
//   aiverse_sim_compare(baseline_json, variant_json, repeats, seed) -> report or error text
//   aiverse_sim_ok()                                                -> 1 if the last call succeeded
//
// A report is the exact JSON text the CLI prints (dump(2), without the final newline), so native and
// WebAssembly outputs can be compared byte for byte. The returned pointer stays valid until the next call.

#include <aiverse/simulation/scenario_json.hpp>
#include <cstdint>
#include <exception>
#include <string>

namespace sj = aiverse::simulation::scenario_json;

namespace {

std::string g_out;
int g_ok = 0;

const char* reply(const sj::json& result) {
    g_out = result.dump(2);
    g_ok = 1;
    return g_out.c_str();
}

const char* fail(const char* what) {
    g_out = what;
    g_ok = 0;
    return g_out.c_str();
}

} // namespace

extern "C" {

const char* aiverse_sim_run(const char* scenario, std::uint32_t seed) {
    try {
        if (!scenario) return fail("Missing scenario");
        return reply(sj::run(sj::parse_text(scenario), seed));
    } catch (const std::exception& e) {
        return fail(e.what());
    }
}

const char* aiverse_sim_compare(const char* baseline, const char* variant, std::uint32_t repeats,
                                std::uint32_t seed) {
    try {
        if (!baseline || !variant) return fail("Missing scenario");
        if (repeats == 0 || repeats > 100) return fail("repeats must be 1..100");
        return reply(sj::compare(sj::parse_text(baseline), sj::parse_text(variant), repeats, seed));
    } catch (const std::exception& e) {
        return fail(e.what());
    }
}

int aiverse_sim_ok() { return g_ok; }

const char* aiverse_sim_version() { return AIVERSE_SIMULATION_VERSION; }

} // extern "C"
