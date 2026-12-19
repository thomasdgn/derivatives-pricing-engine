#ifndef FINANCE_VALIDATION_H
#define FINANCE_VALIDATION_H
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace finance_detail {
template <typename T>
inline constexpr bool is_character =
    std::is_same_v<std::decay_t<T>, char> ||
    std::is_same_v<std::decay_t<T>, signed char> ||
    std::is_same_v<std::decay_t<T>, unsigned char> ||
    std::is_same_v<std::decay_t<T>, wchar_t> ||
    std::is_same_v<std::decay_t<T>, char16_t> ||
    std::is_same_v<std::decay_t<T>, char32_t>;

template <typename T>
inline constexpr bool invalid_number =
    !std::is_arithmetic_v<std::decay_t<T>> ||
    std::is_same_v<std::decay_t<T>, bool> || is_character<T>;

template <typename T>
inline constexpr bool invalid_index = !std::is_same_v<std::decay_t<T>, int>;

inline void requireFinite(double value, const char* name)
{
    if (!std::isfinite(value))
        throw std::invalid_argument(std::string(name) + " must be finite.");
}
inline void requireNonNegative(double value, const char* name)
{
    requireFinite(value, name);
    if (value < 0.0)
        throw std::invalid_argument(std::string(name) + " must be non-negative.");
}
inline void requirePositive(double value, const char* name)
{
    requireFinite(value, name);
    if (value <= 0.0)
        throw std::invalid_argument(std::string(name) + " must be positive.");
}
inline double checkedResult(long double value)
{
    if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<double>::max())
        throw std::overflow_error("The result exceeds the finite double range.");
    return static_cast<double>(value);
}
inline double assetFromLog(long double logPrice)
{
    if (!std::isfinite(logPrice))
        throw std::overflow_error("Invalid logarithmic asset price.");
    return checkedResult(std::exp(logPrice));
}
}
#endif

