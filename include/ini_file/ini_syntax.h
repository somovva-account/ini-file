#pragma once

#include <string_view>

namespace ini_file::detail {

inline constexpr std::string_view kBlanks = " \t\r\n";

inline bool is_blank(char c) {
    return c == ' ' || c == '\t';
}

inline bool is_quote(char c) {
    return c == '"' || c == '\'';
}

inline std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(kBlanks);
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(kBlanks);
    return text.substr(first, last - first + 1);
}

/// Снимает одну пару одинаковых кавычек (`"` или `'`), обрамляющих значение.
inline std::string_view unquote(std::string_view value) {
    if (value.size() >= 2 && is_quote(value.front()) && value.back() == value.front()) {
        return value.substr(1, value.size() - 2);
    }
    return value;
}

}  // namespace ini_file::detail
