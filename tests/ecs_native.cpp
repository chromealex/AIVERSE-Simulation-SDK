#include <aiverse/simulation/native_ecs.hpp>
#include <engine/core/ApiVersion.h>
#include <engine/sim/Replay.h>
#include <iostream>
#include <type_traits>

using namespace aiverse;
using namespace aiverse::simulation;
static_assert(kApiVersionMajor == 5);

#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

// The published API 5 pin uses virtual modules. The release host registers
// a concrete type and owns it through a final GameModule wrapper.
struct ConcreteHost {};
using TestBase = std::conditional_t<std::is_polymorphic_v<GameModule>, GameModule, ConcreteHost>;

struct Host final : TestBase {
    Entity desk, warehouseId, plan;
    std::string name() const { return "ecs-scenarios"; }
    void setup(Simulation& sim, const Json&, const Json&) {
        native::register_scenarios(sim);
        auto& world = sim.world();
        desk = campus::open(world);
        warehouseId = warehouse::open(world);
        plan = scenario::install(world, {100, {{9, 2, {{12, 1}}}, {8, 1}, {7, 1}},
            {{5, 0, {{9, 5, 1, {8}, 3}}, {7}, 1}, {6, 3, {{9, 2}}}}});
        sim.addSystem(SystemAccess::named("sdk.queue")
            .write<campus::Desk, warehouse::Warehouse, warehouse::Aisle>().stage("economy"),
            [this](Simulation& host) {
                (void)campus::serve(host.world(), desk, {host.tick(), 2});
                (void)warehouse::advance(host.world(), warehouseId, {{7, 0, 0, 1}, {3, 0, 0, 1}});
            });
    }
    void applyCommand(Simulation& sim, const Command& cmd) {
        if (cmd.type == 709) {
            const auto pool = sim.world().tryGetConst<scenario::PlanEntities>(plan)->pools.front();
            sim.world().get<scenario::PoolSpec>(pool).value.capacity = 1;
        }
    }
    void hashState(Simulation&, Hasher&) {}
    bool serializeState(Simulation&, Archive&) { return true; }
    int result(Simulation&) { return 0; }
};

struct Match {
    Host* owner = new Host;
    Simulation sim{{}, std::unique_ptr<Host>(owner)};
    explicit Match(bool cow) {
        sim.setup(Json::object(), Json::object());
        sim.world().enableCowSnapshots(cow);
        sim.setAccessAudit(true);
    }
    void to(unsigned tick) {
        while (sim.tick() < tick) CHECK(sim.stepWithInput({}));
    }
};

void verify(bool cow) {
    Match live(cow), restored(cow);
    Command cmd{};
    cmd.type = 709;
    cmd.tick = 6;
    cmd.seq = 1;
    live.sim.inject(cmd);
    live.to(4);
    SimSnapshot snap;
    live.sim.saveState(snap);
    const auto bytes = live.sim.serialize();
    CHECK(!bytes.empty());
    CHECK(restored.sim.deserialize(bytes));
    CHECK(restored.sim.checksum() == live.sim.checksum());
    for (unsigned tick = 5; tick <= 18; ++tick) {
        live.to(tick);
        restored.to(tick);
        CHECK(restored.sim.checksum() == live.sim.checksum());
    }
    CHECK(live.sim.accessViolations().empty() && restored.sim.accessViolations().empty());
    const auto end = live.sim.checksum();
    CHECK(live.sim.world().get<campus::Desk>(live.owner->desk).last_departure == 36);
    CHECK(scenario::run(live.sim.world(), live.owner->plan, 2) ==
          scenario::run(restored.sim.world(), restored.owner->plan, 2));
    CHECK(scenario::snapshot(live.sim.world(), live.owner->plan).pools[0].capacity == 1);
    Replay recording;
    recording.commands = live.sim.executedCommands();
    recording.endTick = live.sim.tick();
    recording.finalChecksum = end;
    Replay decoded;
    CHECK(decoded.decode(recording.encode()) && decoded.playableHere() && decoded.commands.size() == 1);
    Match replay(cow);
    for (const auto& c : decoded.commands) replay.sim.inject(c);
    replay.to(decoded.endTick);
    CHECK(replay.sim.checksum() == decoded.finalChecksum);
    live.sim.loadState(snap);
    CHECK(scenario::snapshot(live.sim.world(), live.owner->plan).pools[0].capacity == 2);
    live.to(18);
    CHECK(live.sim.checksum() == end);
    const auto bad = [&](const std::string& data) {
        CHECK(!data.empty() && !restored.sim.deserialize(data));
        CHECK(restored.sim.checksum() == end);
    };
    bad(bytes.substr(0, bytes.size() - 3));
    bad(bytes + "x");
    // Valid stream checksum, invalid ownership graph.
    auto& w = live.sim.world().get<warehouse::Warehouse>(live.owner->warehouseId);
    w.aisles[2] = w.aisles[0];
    bad(live.sim.serialize());
    live.sim.loadState(snap);
    const auto child = live.sim.world().get<scenario::PlanEntities>(live.owner->plan).jobs.front();
    live.sim.world().get<scenario::PlanEntities>(live.owner->plan).jobs[1] = child;
    bad(live.sim.serialize());
    live.sim.loadState(snap);
    // A single entity cannot represent both a desk and a job.
    live.sim.world().add<campus::Desk>(child);
    bad(live.sim.serialize());
    live.sim.loadState(snap);
    live.sim.world().get<scenario::JobSpec>(child).plan = live.owner->desk;
    bad(live.sim.serialize());
}

int main() {
    try {
        verify(false);
        verify(true);
        std::cout << "API " << kApiVersionString << " persistence, access audit, transactional load and replay passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
