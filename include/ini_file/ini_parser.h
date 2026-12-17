#pragma once

#include <cstddef>
#include <istream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "ini_file/ini_document.h"

namespace ini_file {

/// Настройки разбора INI-текста.
struct ParseOptions {
    /// Отбрасывать комментарий в конце строки: `;` или `#`, перед которым стоит
    /// пробел или табуляция.
    bool allow_inline_comments = false;
};

/// Строка, которую разбор не смог интерпретировать и пропустил.
struct ParseIssue {
    std::size_t line = 0;  ///< Номер строки в тексте, с единицы.
    std::string message;   ///< Причина, по которой строка пропущена.

    friend bool operator==(const ParseIssue& lhs, const ParseIssue& rhs) {
        return lhs.line == rhs.line && lhs.message == rhs.message;
    }
};

/// Результат разбора INI-текста.
struct ParseResult {
    IniDocument document;
    std::vector<ParseIssue>
        issues;  ///< Пропущенные строки в порядке следования в тексте.
};

namespace detail {

inline constexpr std::string_view kUtf8Bom = "\xEF\xBB\xBF";
inline constexpr std::string_view kBlanks = " \t\r\n";

inline std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(kBlanks);
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(kBlanks);
    return text.substr(first, last - first + 1);
}

/// Отбрасывает комментарий, начинающийся с `;` или `#` после пробела или
/// табуляции.
inline std::string_view strip_inline_comment(std::string_view line) {
    for (std::size_t i = 1; i < line.size(); ++i) {
        const bool starts_comment = line[i] == ';' || line[i] == '#';
        const bool after_blank = line[i - 1] == ' ' || line[i - 1] == '\t';
        if (starts_comment && after_blank) {
            return line.substr(0, i);
        }
    }
    return line;
}

inline bool is_comment_line(std::string_view line) {
    return line.front() == ';' || line.front() == '#';
}

}  // namespace detail

/**
 * @brief Разбирает INI-текст из потока.
 * @details Правила разбора:
 * - строка, начинающаяся с `;` или `#`, и пустая строка пропускаются;
 * - `[имя]` начинает секцию; параметры до первой секции лежат вне секций;
 * - строка `имя=значение` делится по первому `=`; пробелы вокруг имени,
 * значения и имени секции отбрасываются, значение может содержать `=`;
 * - повторный параметр заменяет предыдущий, повторная секция дополняет прежнюю;
 * - ведущий BOM UTF-8 и `\r` перед концом строки игнорируются;
 * - длина имён и значений не ограничена.
 *
 * Строка, не являющаяся комментарием, секцией или параметром, пропускается и
 * попадает в `ParseResult::issues` с номером строки.
 * @param input Поток с текстом; читается до конца.
 * @param options Настройки разбора.
 * @return Документ и список пропущенных строк.
 */
inline ParseResult parse_ini(std::istream& input,
                             const ParseOptions& options = {}) {
    ParseResult result;
    std::string current_section;
    std::string raw_line;
    std::size_t line_number = 0;

    while (std::getline(input, raw_line)) {
        ++line_number;
        std::string_view line = raw_line;
        if (line_number == 1 &&
            line.substr(0, detail::kUtf8Bom.size()) == detail::kUtf8Bom) {
            line.remove_prefix(detail::kUtf8Bom.size());
        }
        line = detail::trim(line);
        if (line.empty() || detail::is_comment_line(line)) {
            continue;
        }
        if (options.allow_inline_comments) {
            line = detail::trim(detail::strip_inline_comment(line));
        }

        if (line.front() == '[') {
            if (line.back() != ']') {
                result.issues.push_back(
                    {line_number, "malformed section header"});
                continue;
            }
            const std::string_view name =
                detail::trim(line.substr(1, line.size() - 2));
            if (!result.document.add_section(name)) {
                result.issues.push_back({line_number, "invalid section name"});
                continue;
            }
            current_section = std::string(name);
            continue;
        }

        const auto equals = line.find('=');
        if (equals == std::string_view::npos) {
            result.issues.push_back({line_number, "missing '=' in parameter"});
            continue;
        }
        const std::string_view name = detail::trim(line.substr(0, equals));
        const std::string_view value = detail::trim(line.substr(equals + 1));
        if (name.empty()) {
            result.issues.push_back({line_number, "empty parameter name"});
            continue;
        }
        if (!result.document.set_value(current_section, name, value)) {
            result.issues.push_back({line_number, "invalid parameter"});
        }
    }
    return result;
}

/// Разбирает INI-текст из строки; правила разбора — см. перегрузку для потока.
inline ParseResult parse_ini(std::string_view text,
                             const ParseOptions& options = {}) {
    std::istringstream input{std::string(text)};
    return parse_ini(input, options);
}

}  // namespace ini_file
