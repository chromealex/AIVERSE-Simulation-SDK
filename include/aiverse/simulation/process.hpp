#pragma once

// Bridge to the AIVERSE process-simulation library.
//
// The discrete-event solver (finite resource pools, capacity calendars,
// priorities, paired comparisons, optimizer, holdout validation) is owned by
// the AIVERSE engine repository as aiverse::lib::process. This SDK never
// re-implements it: it adds scenario formats, adapters and tools on top.

#include <aiverse/simulation/campus.hpp>
#include <aiverselib/process/ProcessSimulation.h>
#include <span>

namespace aiverse::simulation::process {

namespace lib = aiverse::lib::process;

// A single help desk expressed as a process scenario: one pool with one slot,
// one single-step job per visit. Job IDs follow input order, so simultaneous
// arrivals keep their order exactly as in campus::simulate.
// The horizon is chosen so every visit completes.
[[nodiscard]] inline lib::Scenario from_campus(std::span<const campus::Visit> visits) {
    lib::Scenario scenario{1, {lib::Pool{1, 1}}, {}};
    lib::Time end = 0;
    lib::Id id = 1;
    for (const auto& visit : visits) {
        end = std::max(end, visit.arrival) + visit.duration;
        scenario.jobs.push_back({id++, visit.arrival, {lib::Step{1, visit.duration}}});
    }
    scenario.horizon = end + 1;
    lib::validate(scenario);
    return scenario;
}

} // namespace aiverse::simulation::process
