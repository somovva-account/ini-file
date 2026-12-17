#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <istream>
#include <string>
#include <string_view>
#include <vector>

#include "ini_file/ini_document.h"
#include "ini_file/ini_syntax.h"

namespace ini_file {

/// Что делать, когда секция или параметр встречаются в файле повторно.
enum class DuplicatePolicy {
    FirstWins,  ///< Действует первое вхождение; повторная секция и повторный параметр пропускаются.
    LastWins,   ///< Повторный параметр заменяет прежний; повторная секция дополняет прежнюю.
};

/**
 * @brief Настройки разбора INI-текста.
 * @details Значения по умолчанию воспроизводят правила Windows
 * (`GetPrivateProfileString`): комментарий — только строка с `;`, комментариев
 * в конце строки нет, параметры до первой секции не читаются, при повторах
 * действует первое вхождение.
 */
struct ParseOptions {
    /// Отбрасывать комментарий в конце строки параметра: маркер комментария после пробела или табуляции.
    bool allow_inline_comments = false;
    /// Считать маркером комментария не только `;`, но и `#`.
    bool hash_comments = false;
    /// Читать параметры до первой `[секции]`; иначе такие строки пропускаются, как в Windows API.
    bool accept_parameters_outside_sections = false;
    DuplicatePolicy duplicates = DuplicatePolicy::FirstWins;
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
    std::vector<ParseIssue> issues;  ///< Пропущенные строки в порядке следования в тексте.
};

namespace detail {

inline constexpr std::string_view kUtf8Bom = "\xEF\xBB\xBF";
inline bool starts_comment(char c, const ParseOptions& options) {
    return c == ';' || (options.hash_comments && c == '#');
}

/**
 * @brief Отбрасывает комментарий в конце значения.
 * @details Комментарий начинается с маркера, перед которым стоит пробел или
 * табуляция. Если значение открывается кавычкой, поиск маркера начинается
 * после закрывающей кавычки.
 */
inline std::string_view strip_inline_comment(std::string_view value, const ParseOptions& options) {
    std::size_t start = 1;
    const std::string_view significant = value.substr(std::min(value.find_first_not_of(" \t"), value.size()));
    if (!significant.empty() && ini_file::detail::is_quote(significant.front())) {
        const auto closing = significant.find(significant.front(), 1);
        if (closing != std::string_view::npos) {
            start = static_cast<std::size_t>(significant.data() - value.data()) + closing + 1;
        }
    }
    for (std::size_t i = start; i < value.size(); ++i) {
        if (starts_comment(value[i], options) && ini_file::detail::is_blank(value[i - 1])) {
            return value.substr(0, i);
        }
    }
    return value;
}

/// Читает поток до конца; признак `bad` потока сохраняется для вызывающего.
inline std::string read_all(std::istream& input) {
    std::string text;
    char chunk[4096];
    while (input.read(chunk, sizeof(chunk)) || input.gcount() > 0) {
        text.append(chunk, static_cast<std::size_t>(input.gcount()));
    }
    return text;
}

/// Выделяет первую строку текста; конец строки — `\n`, `\r\n` или одиночный `\r`.
inline std::string_view take_line(std::string_view& text) {
    const auto end = text.find_first_of("\r\n");
    if (end == std::string_view::npos) {
        const std::string_view line = text;
        text = {};
        return line;
    }
    const std::string_view line = text.substr(0, end);
    const bool crlf = text[end] == '\r' && end + 1 < text.size() && text[end + 1] == '\n';
    text.remove_prefix(end + (crlf ? 2 : 1));
    return line;
}

}  // namespace detail

/**
 * @brief Разбирает INI-текст.
 * @details Правила разбора (при `ParseOptions` по умолчанию совпадают с Windows):
 * - концом строки служит `\n`, `\r\n` или одиночный `\r`; ведущий BOM UTF-8 игнорируется;
 * - строка, начинающаяся с `;` (после пробелов), и пустая строка пропускаются;
 * - `[имя]` начинает секцию; текст после первой `]` на той же строке игнорируется;
 * - параметры до первой секции игнорируются, если не задано
 *   `accept_parameters_outside_sections`;
 * - строка `имя=значение` делится по первому `=`; пробелы и табуляции вокруг имени, значения
 *   и имени секции отбрасываются; значение может содержать `=`;
 * - одна пара одинаковых кавычек (`"` или `'`), обрамляющая значение, снимается;
 * - имена сравниваются без учёта регистра ASCII-букв; длина имён и значений не ограничена.
 *
 * Строка, которую нельзя прочитать как комментарий, секцию или параметр, а также
 * повтор, отброшенный по `ParseOptions::duplicates`, пропускается и попадает в
 * `ParseResult::issues` с номером строки.
 * @param text Текст файла.
 * @param options Настройки разбора.
 * @return Документ и список пропущенных строк.
 */
inline ParseResult parse_ini(std::string_view text, const ParseOptions& options = {}) {
    ParseResult result;
    std::string current_section;
    bool skip_section_body = false;
    std::size_t line_number = 0;

    if (text.substr(0, detail::kUtf8Bom.size()) == detail::kUtf8Bom) {
        text.remove_prefix(detail::kUtf8Bom.size());
    }

    while (!text.empty()) {
        std::string_view line = detail::trim(detail::take_line(text));
        ++line_number;
        if (line.empty() || detail::starts_comment(line.front(), options)) {
            continue;
        }

        if (line.front() == '[') {
            const auto closing = line.find(']');
            if (closing == std::string_view::npos) {
                result.issues.push_back({line_number, "malformed section header"});
                continue;
            }
            const std::string_view name = detail::trim(line.substr(1, closing - 1));
            if (!is_valid_section_name(name)) {
                result.issues.push_back({line_number, "invalid section name"});
                skip_section_body = true;
                continue;
            }
            if (options.duplicates == DuplicatePolicy::FirstWins &&
                result.document.has_section(name)) {
                result.issues.push_back({line_number, "duplicate section ignored"});
                skip_section_body = true;
                continue;
            }
            result.document.add_section(name);
            current_section = std::string(name);
            skip_section_body = false;
            continue;
        }

        if (skip_section_body) {
            continue;
        }
        const auto equals = line.find('=');
        if (equals == std::string_view::npos) {
            result.issues.push_back({line_number, "missing '=' in parameter"});
            continue;
        }
        if (current_section.empty() && !options.accept_parameters_outside_sections) {
            result.issues.push_back({line_number, "parameter outside section ignored"});
            continue;
        }
        const std::string_view name = detail::trim(line.substr(0, equals));
        if (name.empty()) {
            result.issues.push_back({line_number, "empty parameter name"});
            continue;
        }
        if (options.duplicates == DuplicatePolicy::FirstWins &&
            result.document.has_parameter(current_section, name)) {
            result.issues.push_back({line_number, "duplicate parameter ignored"});
            continue;
        }
        std::string_view raw_value = line.substr(equals + 1);
        if (options.allow_inline_comments) {
            raw_value = detail::strip_inline_comment(raw_value, options);
        }
        const std::string_view value =
            ini_file::detail::unquote(detail::trim(raw_value));

        // Секция, имя и значение уже обрезаны и разобраны выше: отказ невозможен.
        const bool stored = result.document.set_value(current_section, name, value);
        assert(stored);
        static_cast<void>(stored);
    }
    return result;
}

/**
 * @brief Читает поток до конца и разбирает его как INI-текст.
 * @details Ошибку чтения вызывающий определяет по `input.bad()`.
 */
inline ParseResult parse_ini(std::istream& input, const ParseOptions& options = {}) {
    return parse_ini(detail::read_all(input), options);
}

}  // namespace ini_file
