#include <aiverse/simulation/aisle_load.hpp>
#include <iostream>

int main() {
    aiverse::simulation::aisle_load::write_csv(std::cout);
    return std::cout.flush() ? 0 : 1;
}
