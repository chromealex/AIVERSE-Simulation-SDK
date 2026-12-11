#pragma once

// AIVERSE engine JSON (aiverse::Json) adapter for <aiverse/simulation/scenario.hpp>.
// Needs the engine root on the include path and engine/data/Json.cpp linked,
// as every engine-based plugin already has.

#include <aiverse/simulation/scenario.hpp>
#include "engine/data/Json.h"
#include <charconv>
#include <string>

namespace aiverse::simulation {

struct AiverseJson {
    using value = aiverse::Json;

    static bool is_object(const value& v) { return v.isObject(); }
    static bool is_array(const value& v) { return v.isArray(); }
    static bool has(const value& v, const char* key) { return v.has(key); }
    static const value& get(const value& v, const char* key) { return v[key]; }
    static std::size_t size(const value& v) { return v.size(); }
    template <class F> static void each_key(const value& v, F f) {
        for (const auto& member : v.members()) f(member.first);
    }
    template <class F> static void each_item(const value& v, F f) {
        for (const auto& item : v.items()) f(item);
    }
    // The literal is kept exactly as written: only a whole decimal integer is accepted.
    static scenario::Integer integer(const value& v, std::int64_t& out) {
        if (!v.isNumber()) return scenario::Integer::not_a_number;
        const auto& s = v.numberLiteral();
        const auto r = std::from_chars(s.data(), s.data() + s.size(), out);
        return r.ec == std::errc{} && r.ptr == s.data() + s.size() ? scenario::Integer::ok
                                                                     : scenario::Integer::malformed;
    }

    static value object() { return value::object(); }
    static value array() { return value::array(); }
    static value number(std::int64_t n) { return value::number(n); }
    static value boolean(bool b) { return value::fromBool(b); }
    static value string(std::string s) { return value::string(std::move(s)); }
    static void set(value& obj, const char* key, value v) { obj.set(key, std::move(v)); }
    static void push(value& arr, value v) { arr.push(std::move(v)); }
};

} // namespace aiverse::simulation
