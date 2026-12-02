/**
 * @file ValueUtils.hpp
 * @brief Value type metadata, token type detection, type promotion, parsing, formatting, and random generation.
 */

#pragma once
#include <string>
#include <sstream>
#include <iomanip>
#include <vector>
#include <cstdlib>
#include <cctype>
#include <type_traits>
#include <cmath>

/**
 * @brief Runtime value types supported by generic visualizer states.
 *
 * Ordered from narrowest to widest (Int < Double < String) so integer comparison
 * directly reflects safe type promotion.
 */
enum class DataType {
    Int = 0,
    Double = 1,
    String = 2
};

/** @brief Returns the human-readable C++ type name for @p dt. */
inline const char* dataTypeName(DataType dt) {
    switch (dt) {
        case DataType::Int: return "int";
        case DataType::Double: return "double";
        case DataType::String: return "string";
    }
    return "int";
}

/**
 * @brief Formats a value of type @p T into a compact display string for node labels.
 *
 * Floating-point values are printed with up to 4 decimal places with trailing zeros
 * and negative-zero artifacts stripped.
 */
template <typename T>
inline std::string formatValue(const T& val) {
    if constexpr (std::is_same_v<T, std::string>) {
        return val;
    } else if constexpr (std::is_floating_point_v<T>) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(4) << val;
        std::string s = oss.str();
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
        if (s == "-0" || s.empty()) s = "0";
        return s;
    } else {
        return std::to_string(val);
    }
}

/**
 * @brief Infers the narrowest DataType capable of representing @p raw (Int, Double, or String).
 */
inline DataType detectTokenType(const std::string& raw) {
    if (raw.empty()) return DataType::String;
    size_t i = 0;
    if (raw[i] == '-' || raw[i] == '+') i++;
    if (i >= raw.size()) return DataType::String;

    bool hasDigit = false;
    bool hasDot = false;
    for (; i < raw.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(raw[i]);
        if (std::isdigit(c)) {
            hasDigit = true;
        } else if (c == '.' && !hasDot) {
            hasDot = true;
        } else {
            return DataType::String;
        }
    }
    if (!hasDigit) return DataType::String;
    return hasDot ? DataType::Double : DataType::Int;
}

/**
 * @brief Returns the wider of @p current and @p incoming (Int -> Double -> String).
 */
inline DataType promoteType(DataType current, DataType incoming) {
    // Relies on DataType enum ordering: Int (0) < Double (1) < String (2).
    return (static_cast<int>(incoming) > static_cast<int>(current)) ? incoming : current;
}

/**
 * @brief Strictly parses @p token into @p out.
 * @return true on a complete, finite parse; false if empty, malformed, or partially consumed.
 */
template <typename T>
inline bool parseValue(const std::string& token, T& out) {
    if (token.empty()) return false;
    if constexpr (std::is_same_v<T, std::string>) {
        out = token;
        return true;
    } else if constexpr (std::is_same_v<T, double>) {
        try {
            size_t pos = 0;
            double v = std::stod(token, &pos);
            // Reject partial parses (e.g. "3.14xyz") and non-finite values (NaN / Inf).
            if (pos != token.size() || !std::isfinite(v)) return false;
            out = v;
            return true;
        } catch (...) {
            return false;
        }
    } else {
        try {
            size_t pos = 0;
            long long v = std::stoll(token, &pos);
            if (pos != token.size()) return false;
            out = static_cast<T>(v);
            return true;
        } catch (...) {
            return false;
        }
    }
}

/**
 * @brief Generates a random sample value of type @p T for quick-populate / demo actions.
 */
template <typename T>
inline T generateRandomValue() {
    if constexpr (std::is_same_v<T, std::string>) {
        static const std::vector<std::string> words = {
            "alfa", "beta", "gamma", "delta", "nodo", "arbol", "treap", "avl",
            "pila", "cola", "heap", "grafo", "lista", "cpp", "datos", "clave",
            "raiz", "hoja", "orden", "rama", "codigo", "vector", "mapa", "hash"
        };
        return words[std::rand() % words.size()];
    } else if constexpr (std::is_floating_point_v<T>) {
        int whole = 1 + std::rand() % 95;
        int frac = (std::rand() % 9 + 1) * 10;
        return static_cast<T>(whole) + static_cast<T>(frac) / static_cast<T>(100.0);
    } else {
        return static_cast<T>(1 + std::rand() % 99);
    }
}
