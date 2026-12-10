#include <aiverse/simulation/campus.hpp>
#include <iostream>

int main() {
    using namespace aiverse::simulation::campus;
    const Visit visits[] = {{0, 5}, {2, 4}, {4, 3}, {15, 2}};
    const Report report = simulate(visits);
    std::cout << "Minutes waiting at the university help desk:";
    for (Minute wait : report.waits) std::cout << ' ' << wait;
    std::cout << "\nMean: " << report.mean_wait << ", longest: " << report.longest_wait
              << ", last departure: " << report.last_departure << '\n';
}
