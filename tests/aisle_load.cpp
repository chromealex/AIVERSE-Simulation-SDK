#include <aiverse/simulation/aisle_load.hpp>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace aiverse::simulation::aisle_load;

int main(int argc, char** argv) {
    static_assert(at(0) == Counts{0, 4, 2, 3});
    static_assert(at(10)[0] == capacity && at(20)[0] == 0);
    static_assert(at(11)[2] == 2 && at(12)[2] == capacity);
    static_assert(at(15)[2] == capacity && at(16)[2] == 2);
    for (std::size_t t = 0; t < 48; ++t) {
        if (at(t) != at(t + 24)) return 1;
        for (const int count : at(t)) {
            if (count < 0 || count > capacity) return 1;
        }
    }
    std::ostringstream empty, sample, full;
    write_csv(empty, 0);
    write_csv(sample, 2);
    write_csv(full);
    if (empty.str() != "minute,A,B,C,D\n" ||
        sample.str() != "minute,A,B,C,D\n0,0,4,2,3\n1,1,4,2,7\n") return 1;
    if (argc != 2) return 1;
    std::ifstream fixture(argv[1]);
    std::ostringstream expected;
    expected << fixture.rdbuf();
    if (!fixture || full.str() != expected.str()) {
        std::cerr << "Generated CSV differs from example\n";
        return 1;
    }
    return 0;
}
