#pragma once

// nlohmann/json adapter for <aiverse/simulation/scenario.hpp>.

#include <aiverse/simulation/scenario.hpp>
#include <nlohmann/json.hpp>
#include <limits>
#include <string>

namespace aiverse::simulation {

struct NlohmannJson {
    using value = nlohmann::ordered_json;

    static bool is_object(const value& v) { return v.is_object(); }
    static bool is_array(const value& v) { return v.is_array(); }
    static bool has(const value& v, const char* key) { return v.is_object() && v.contains(key); }
    static const value& get(const value& v, const char* key) {
        static const value null;
        if (!v.is_object()) return null;
        const auto it = v.find(key);
        return it == v.end() ? null : *it;
    }
    static std::size_t size(const value& v) { return v.is_array() || v.is_object() ? v.size() : 0; }
    template <class F> static void each_key(const value& v, F f) {
        for (const auto& [key, item] : v.items()) { (void)item; f(key); }
    }
    template <class F> static void each_item(const value& v, F f) {
        for (const auto& item : v) f(item);
    }
    static scenario::Integer integer(const value& v, std::int64_t& out) {
        if (!v.is_number()) return scenario::Integer::not_a_number;
        if (v.is_number_float()) return scenario::Integer::malformed;
        if (v.is_number_unsigned()) {
            const auto u = v.get<std::uint64_t>();
            if (u > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return scenario::Integer::malformed;
            out = static_cast<std::int64_t>(u);
            return scenario::Integer::ok;
        }
        out = v.get<std::int64_t>();
        return scenario::Integer::ok;
    }

    static value object() { return value::object(); }
    static value array() { return value::array(); }
    static value number(std::int64_t n) { return n; }
    static value boolean(bool b) { return b; }
    static value string(std::string s) { return s; }
    static void set(value& obj, const char* key, value v) { obj[key] = std::move(v); }
    static void push(value& arr, value v) { arr.push_back(std::move(v)); }
};

} // namespace aiverse::simulation
