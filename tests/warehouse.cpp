#include <aiverse/simulation/warehouse.hpp>
#include <iostream>
#include <sstream>

using namespace aiverse::simulation::warehouse;

enum class Failure { invalid, overflow };

bool rejects(const std::vector<Demand>& plan, Failure expected = Failure::invalid) {
    std::ostringstream out;
    try { write_csv(out, plan); }
    catch (const std::invalid_argument&) { return expected == Failure::invalid && out.str().empty(); }
    catch (const std::overflow_error&) { return expected == Failure::overflow && out.str().empty(); }
    return false;
}

int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* message) {
        if (!ok) { std::cerr << message << '\n'; ++failures; }
    };
    std::vector<Demand> plan(8);
    plan[0] = {{14, 1, 3, 0}, {2, 2, 1, 0}};
    plan[1] = {{1, 2, 0, 0}, {0, 0, 1, 0}};
    plan[2].throughput = {5, 2, 1, 1};
    plan[3].throughput = {20, 0, 0, 0};
    const auto series = simulate(plan);
    check(series[0].queued == Counts{10, 0, 2, 0}, "Capacity and independent queues");
    check(series[1].upstream[0] == 3 && series[2].queued[0] == 8, "Backlog reenters");
    check(series[3].completed[0] == 8 && series[3].queued[0] == 0, "Drain");
    Counts previous{};
    for (std::size_t t = 0; t < plan.size(); ++t) {
        const auto& row = series[t];
        for (std::size_t i = 0; i < previous.size(); ++i) {
            check(previous[i] + plan[t].arrivals[i] ==
                  row.completed[i] + row.queued[i] + row.upstream[i], "Conservation");
            check(row.completed[i] <= plan[t].throughput[i], "Service limit");
            previous[i] = row.queued[i] + row.upstream[i];
        }
    }
    std::ostringstream csv;
    write_csv(csv, plan);
    check(csv.str() == "minute,A,B,C,D\n0,10,0,2,0\n1,10,2,1,0\n2,8,0,0,0\n"
                       "3,0,0,0,0\n4,0,0,0,0\n5,0,0,0,0\n6,0,0,0,0\n7,0,0,0,0\n", "CSV schema");
    check(rejects(std::vector<Demand>(7)) &&
          rejects(std::vector<Demand>(61)), "Invalid horizon");
    check(simulate(std::vector<Demand>(60)).size() == 60, "Maximum horizon");
    plan.back().arrivals[0] = -1;
    check(rejects(plan), "Negative arrivals");
    plan.back() = {};
    plan.back().throughput[3] = -1;
    check(rejects(plan), "Negative throughput");
    plan.back() = {};
    plan[0].arrivals[3] = std::numeric_limits<int>::max();
    plan[1].arrivals[3] = 1;
    check(rejects(plan, Failure::overflow), "Overflow");
    plan[1].throughput[3] = 1;
    check(simulate(plan)[1].upstream[3] == std::numeric_limits<int>::max() - capacity,
          "Representable net counts at integer boundary");
    return failures != 0;
}
