#include <aiverse/simulation/warehouse.hpp>
#include <iostream>
#include <string_view>

using namespace aiverse::simulation::warehouse;

int main(int argc, char** argv) {
    const bool extra_staff = argc == 2 && std::string_view(argv[1]) == "--extra-staff";
    if (argc > 1 && !extra_staff) {
        std::cerr << "Usage: warehouse_demo [--extra-staff]\n";
        return 2;
    }
    std::array<Demand, 24> plan{};
    for (int t = 0; t < 24; ++t) {
        // A receives a bulk delivery. C has a short service interruption.
        // B is balanced. D handles small periodic batches.
        plan[t].arrivals = {t >= 4 && t < 10 ? 6 : 1, 2, 2, t % 4 == 0 ? 6 : 0};
        plan[t].throughput = {extra_staff && t >= 4 && t < 10 ? 5 : 3,
                              2, t >= 8 && t < 12 ? 0 : 3, 2};
    }
    const auto series = simulate(plan);
    int peak = 0, congested = 0;
    for (const auto& row : series) {
        peak = std::max(peak, row.upstream[0]);
        if (row.upstream[0] > 0) ++congested;
    }
    std::cerr << "A: peak upstream requests = " << peak
              << ", minutes with upstream backlog = " << congested << '\n';
    write_csv(std::cout, plan);
    return std::cout.flush() ? 0 : 1;
}
