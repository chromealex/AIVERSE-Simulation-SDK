// aiverse-sim: run or compare JSON process scenarios from the command line.
//
//   aiverse-sim run <scenario.json|-> [--seed N]
//   aiverse-sim compare <baseline.json> <variant.json> [--repeats N] [--seed N]
//
// Prints one JSON document on standard output. Errors go to standard error
// with exit code 2 for usage and 1 for invalid scenarios.

#include <aiverse/simulation/scenario_json.hpp>
#include <charconv>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace sj = aiverse::simulation::scenario_json;

namespace {

int usage() {
    std::cerr << "Usage:\n"
                 "  aiverse-sim run <scenario.json|-> [--seed N]\n"
                 "  aiverse-sim compare <baseline.json> <variant.json> [--repeats N] [--seed N]\n";
    return 2;
}

std::string read_all(const std::string& path) {
    if (path == "-") return {std::istreambuf_iterator<char>(std::cin), {}};
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open " + path);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

bool parse_count(std::string_view text, std::uint64_t max, std::uint64_t& out) {
    const auto r = std::from_chars(text.data(), text.data() + text.size(), out);
    return r.ec == std::errc{} && r.ptr == text.data() + text.size() && out <= max;
}

} // namespace

int main(int argc, char** argv) {
    std::vector<std::string_view> args(argv + 1, argv + argc);
    if (args.empty()) return usage();
    const auto command = args[0];
    std::vector<std::string> files;
    std::uint64_t seed = 1, repeats = 20;
    for (std::size_t i = 1; i < args.size(); ++i) {
        if (args[i] == "--seed" || args[i] == "--repeats") {
            if (i + 1 >= args.size()) return usage();
            const bool is_seed = args[i] == "--seed";
            if (!parse_count(args[i + 1], is_seed ? 2147483647 : 100, is_seed ? seed : repeats)) return usage();
            ++i;
        } else {
            files.emplace_back(args[i]);
        }
    }
    try {
        sj::json out;
        if (command == "run" && files.size() == 1) {
            out = sj::run(sj::parse_text(read_all(files[0])), seed);
        } else if (command == "compare" && files.size() == 2) {
            out = sj::compare(sj::parse_text(read_all(files[0])), sj::parse_text(read_all(files[1])),
                              static_cast<std::uint32_t>(repeats), seed);
        } else {
            return usage();
        }
        std::cout << out.dump(2) << '\n';
        return std::cout.flush() ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << "aiverse-sim: " << e.what() << '\n';
        return 1;
    }
}
