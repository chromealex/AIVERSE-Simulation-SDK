#include <aiverse/simulation/campus.hpp>
#include <aiverse/simulation/warehouse.hpp>
#ifdef AIVERSE_TEST_PROCESS
#include <aiverse/simulation/process.hpp>
#include <aiverse/simulation/scenario_ecs.hpp>
#endif
#include <iostream>

using namespace aiverse;
using namespace aiverse::simulation;

#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

template<class Error = std::invalid_argument, class F>
void rejects(F fn) {
    try { fn(); } catch (const Error&) { return; }
    throw std::runtime_error("Expected failure");
}

void classroom(bool cow) {
    World world;
    world.enableCowSnapshots(cow);
    const auto first = campus::open(world);
    const auto second = campus::open(world);
    CHECK(campus::serve(world, first, {3, 5}) == 0);
    CHECK(campus::serve(world, second, {3, 1}) == 0);
    const auto site = warehouse::open(world);
    const auto another = warehouse::open(world);
    const auto aisles = world.get<warehouse::Warehouse>(site).aisles;
    const auto other = world.get<warehouse::Warehouse>(another).aisles;
    const warehouse::Demand surge{{17, 0, 0, 3}, {2, 0, 0, 1}};
    CHECK(warehouse::advance(world, site, surge).upstream[0] == 5);
    CHECK(world.get<warehouse::Aisle>(other[0]).outstanding == 0);
    const World before = world;
    for (int repeat = 0; repeat != 2; ++repeat) {
        CHECK(campus::serve(world, first, {3, 1}) == 5);
        CHECK(campus::serve(world, second, {3, 1}) == 1);
        rejects([&]{ (void)campus::serve(world, first, {2, 1}); });
        CHECK(world.get<campus::Desk>(first).last_departure == 9);
        auto invalid = surge;
        invalid.throughput.back() = -1;
        rejects([&]{ (void)warehouse::advance(world, site, invalid); });
        CHECK(world.get<warehouse::Aisle>(aisles[0]).outstanding == 15);
        CHECK(world.get<warehouse::Warehouse>(site).elapsed == 1);
        CHECK(warehouse::advance(world, site, surge).upstream[0] == 20);
        world = before;
    }
    world.destroy(aisles[3]);
    const auto replacement = world.create();
    CHECK(replacement.index == aisles[3].index && replacement != aisles[3]);
    world.add<warehouse::Aisle>(replacement, site, std::size_t(3));
    rejects([&]{ (void)warehouse::advance(world, site, surge); });
    warehouse::close(world, site);
    CHECK(world.alive(replacement) && world.alive(another));
    world.destroy(first);
    rejects([&]{ (void)campus::serve(world, first, {5, 1}); });
}

#ifdef AIVERSE_TEST_PROCESS
void process_case(bool cow) {
    namespace P = aiverse::lib::process;
    World world;
    world.enableCowSnapshots(cow);
    const campus::Visit visits[] = {{0, 5}, {1, 2}, {1, 1}};
    auto baseline = process::from_campus(visits);
    const auto first = scenario::install(world, baseline);
    auto variant = baseline;
    variant.pools.front().capacity = 2;
    const auto second = scenario::install(world, variant);
    CHECK(world.countExisting<scenario::JobSpec>() == 6);
    CHECK(world.countExisting<scenario::PoolSpec>() == 2);
    CHECK(scenario::compare(world, first, second, 8, 77) == P::compare(baseline, variant, 8, 77));
    const auto links = world.get<scenario::PlanEntities>(first);
    const auto other = world.get<scenario::PlanEntities>(second);
    const World before = world;
    world.get<scenario::PoolSpec>(links.pools[0]).value.capacity = 2;
    CHECK(scenario::run(world, first, 9) == P::run(variant, 9));
    world = before;
    CHECK(scenario::run(world, first, 9) == P::run(baseline, 9));
    world.get<scenario::PlanEntities>(first).jobs[1] = other.jobs[0];
    rejects([&]{ (void)scenario::run(world, first, 9); });
    world = before;
    world.destroy(links.jobs.back());
    const auto recycled = world.create();
    world.add<scenario::JobSpec>(recycled, first, baseline.jobs.back());
    rejects([&]{ (void)scenario::run(world, first, 9); });
    scenario::erase(world, first);
    CHECK(world.alive(recycled));
    CHECK(scenario::run(world, second, 9) == P::run(variant, 9));
    scenario::erase(world, second);
    CHECK(world.countExisting<scenario::PlanEntities>() == 0);
    CHECK(world.countExisting<scenario::JobSpec>() == 1);
    baseline.jobs[1].id = baseline.jobs[0].id;
    rejects([&]{ (void)scenario::install(world, baseline); });
    CHECK(world.countExisting<scenario::PlanEntities>() == 0);
    const campus::Visit too_long[] = {{0, std::numeric_limits<campus::Minute>::max()}};
    rejects([&]{ (void)process::from_campus(too_long); });
    const campus::Visit overflow[] = {{0, std::numeric_limits<campus::Minute>::max()}, {1, 1}};
    rejects<std::overflow_error>([&]{ (void)process::from_campus(overflow); });
}
#endif

int main() {
    try {
        for (const bool cow : {false, true}) {
            classroom(cow);
#ifdef AIVERSE_TEST_PROCESS
            process_case(cow);
#endif
        }
        std::cout << "ECS isolation, deep/COW restore, stale links and invalid transitions passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
