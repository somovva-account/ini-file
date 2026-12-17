#pragma once

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>

namespace ini_file {

namespace detail {

template <typename T>
inline constexpr bool kAlwaysFalse = false;

inline std::string to_lower_ascii(std::string_view text) {
    std::string lower(text);
    std::transform(
        lower.begin(), lower.end(), lower.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return lower;
}

inline std::optional<bool> parse_bool(std::string_view text) {
    const std::string lower = to_lower_ascii(text);
    if (lower == "true" || lower == "1" || lower == "yes" || lower == "on") {
        return true;
    }
    if (lower == "false" || lower == "0" || lower == "no" || lower == "off") {
        return false;
    }
    return std::nullopt;
}

/// Снимает ведущий '+', который std::from_chars не принимает; "+-5"
/// отвергается.
inline std::optional<std::string_view> strip_leading_plus(
    std::string_view text) {
    if (text.empty() || text.front() != '+') {
        return text;
    }
    text.remove_prefix(1);
    if (text.empty() || text.front() == '+' || text.front() == '-') {
        return std::nullopt;
    }
    return text;
}

template <typename T>
std::optional<T> parse_number(std::string_view text) {
    const auto digits = strip_leading_plus(text);
    if (!digits) {
        return std::nullopt;
    }
    T value{};
    const char* const begin = digits->data();
    const char* const end = begin + digits->size();
    const auto [stop, error] = std::from_chars(begin, end, value);
    if (error != std::errc{} || stop != end) {
        return std::nullopt;
    }
    if constexpr (std::is_floating_point_v<T>) {
        if (!std::isfinite(value)) {
            return std::nullopt;
        }
    }
    return value;
}

template <typename T>
std::string number_to_string(T value) {
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
    return std::string(buffer, result.ptr);
}

}  // namespace detail

/**
 * @brief Преобразует текст значения параметра в тип `T`.
 * @details Преобразование строгое: весь текст должен быть значением заданного
 * типа, пробелы вокруг значения не допускаются. Поддерживаются `std::string`,
 * `bool`, целые и вещественные числа в десятичной записи (перед числом
 * допускается `+`; бесконечности и NaN отвергаются), перечисления (по
 * числовому значению). Значения `bool` читаются без учёта регистра:
 * `true/yes/on/1` и `false/no/off/0`.
 * @tparam T Тип результата; для неподдерживаемого типа код не компилируется.
 * @param text Текст значения.
 * @return Значение либо `std::nullopt`, если текст не является значением типа
 * `T` или выходит за его диапазон.
 */
template <typename T>
std::optional<T> parse_value(std::string_view text) {
    if constexpr (std::is_same_v<T, std::string>) {
        return std::string(text);
    } else if constexpr (std::is_same_v<T, bool>) {
        return detail::parse_bool(text);
    } else if constexpr (std::is_integral_v<T> || std::is_floating_point_v<T>) {
        return detail::parse_number<T>(text);
    } else if constexpr (std::is_enum_v<T>) {
        const auto number = parse_value<std::underlying_type_t<T>>(text);
        if (!number) {
            return std::nullopt;
        }
        return static_cast<T>(*number);
    } else {
        static_assert(detail::kAlwaysFalse<T>,
                      "Unsupported value type for ini_file");
    }
}

/**
 * @brief Преобразует значение в текст параметра.
 * @details Строки записываются как есть, `bool` — как `true`/`false`,
 * вещественные числа — кратчайшим представлением, которое читается обратно
 * в то же число; перечисления записываются числом.
 * @tparam T Тип значения; для неподдерживаемого типа код не компилируется.
 * @param value Значение.
 * @return Текстовое представление значения.
 */
template <typename T>
std::string format_value(const T& value) {
    if constexpr (std::is_convertible_v<const T&, std::string_view>) {
        return std::string(std::string_view(value));
    } else if constexpr (std::is_same_v<T, bool>) {
        return value ? "true" : "false";
    } else if constexpr (std::is_integral_v<T> || std::is_floating_point_v<T>) {
        return detail::number_to_string(value);
    } else if constexpr (std::is_enum_v<T>) {
        return detail::number_to_string(
            static_cast<std::underlying_type_t<T>>(value));
    } else {
        static_assert(detail::kAlwaysFalse<T>,
                      "Unsupported value type for ini_file");
    }
}

}  // namespace ini_file
