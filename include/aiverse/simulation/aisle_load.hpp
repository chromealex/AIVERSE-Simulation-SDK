#pragma once

#include <array>
#include <cstddef>
#include <ostream>

namespace aiverse::simulation::aisle_load {

inline constexpr int capacity = 10;
using Counts = std::array<int, 4>;

// A repeatable 24-minute classroom fixture. Each column is independent.
// A rises then falls, B holds steady, C has a short surge, D alternates.
[[nodiscard]] constexpr Counts at(std::size_t minute) noexcept {
    const int t = static_cast<int>(minute % 24);
    const int ramp = t <= 10 ? t : (t < 20 ? 20 - t : 0);
    return {ramp, 4, t >= 12 && t < 16 ? capacity : 2, t % 2 == 0 ? 3 : 7};
}

inline void write_csv(std::ostream& out, std::size_t minutes = 24) {
    out << "minute,A,B,C,D\n";
    for (std::size_t minute = 0; minute < minutes; ++minute) {
        out << minute;
        for (const int count : at(minute)) out << ',' << count;
        out << '\n';
    }
}

} // namespace aiverse::simulation::aisle_load
