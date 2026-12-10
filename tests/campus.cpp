#include <aiverse/simulation/campus.hpp>
#include <initializer_list>
#include <iostream>

using namespace aiverse::simulation::campus;

template<class Exception>
bool rejects(std::initializer_list<Visit> input) {
    try { (void)simulate(input); }
    catch (const Exception&) { return true; }
    return false;
}

int main() {
    int failures = 0;
    const auto check = [&](bool ok, const char* message) {
        if (!ok) { std::cerr << message << '\n'; ++failures; }
    };
    const auto empty = simulate({});
    check(empty.waits.empty() && empty.mean_wait == 0 && empty.longest_wait == 0 &&
          empty.last_departure == 0, "Empty day");
    const Visit visits[] = {{0, 5}, {2, 4}, {4, 3}, {15, 2}};
    const auto report = simulate(visits);
    check(report.waits == std::vector<Minute>{0, 3, 5, 0}, "Queue and idle gap");
    check(report.mean_wait == 2 && report.longest_wait == 5 && report.last_departure == 17,
          "Summary statistics");
    const Visit tied[] = {{4, 7}, {4, 1}, {12, 4}};
    check(simulate(tied).waits == std::vector<Minute>{0, 7, 0}, "Ties and exact departure");
    check(rejects<std::invalid_argument>({{-1, 1}}), "Negative arrival");
    check(rejects<std::invalid_argument>({{1, 1}, {0, 1}}), "Out of order");
    check(rejects<std::invalid_argument>({{1, 0}}), "Zero duration");
    check(rejects<std::invalid_argument>({{1, -1}}), "Negative duration");
    check(rejects<std::overflow_error>({{0, std::numeric_limits<Minute>::max()}, {1, 1}}),
          "Departure overflow");
    return failures != 0;
}
