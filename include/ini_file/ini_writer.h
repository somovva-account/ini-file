#pragma once

#include <cstddef>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>

#include "ini_file/ini_document.h"
#include "ini_file/ini_syntax.h"

namespace ini_file {

namespace detail {

/// Проверяет, что в значении есть маркер комментария (`;` или `#`) после пробела или табуляции.
inline bool has_comment_like_tail(std::string_view value) {
    for (std::size_t i = 1; i < value.size(); ++i) {
        if ((value[i] == ';' || value[i] == '#') && ini_file::detail::is_blank(value[i - 1])) {
            return true;
        }
    }
    return false;
}

/// Проверяет, что значение, записанное как есть, прочиталось бы иначе: обрезались бы пробелы, сняты кавычки или отброшен «комментарий».
inline bool needs_quotes(std::string_view value) {
    if (value.empty()) {
        return false;
    }
    return ini_file::detail::is_blank(value.front()) || ini_file::detail::is_blank(value.back()) ||
           ini_file::detail::unquote(value).size() != value.size() ||
           has_comment_like_tail(value);
}

inline void write_parameters(const IniDocument::Parameters& parameters, std::ostream& output) {
    for (const auto& [name, value] : parameters) {
        output << name << '=';
        if (needs_quotes(value)) {
            output << '"' << value << '"';
        } else {
            output << value;
        }
        output << '\n';
    }
}

}  // namespace detail

/**
 * @brief Записывает документ в поток в формате INI.
 * @details Сначала идут параметры вне секций, затем секции в порядке следования
 * в документе; блоки разделены пустой строкой. Пустая секция записывается
 * заголовком. Каждый параметр записывается строкой `имя=значение`; значение
 * берётся в двойные кавычки, если без них при чтении оно изменилось бы
 * (пробелы по краям, обрамляющие кавычки, маркер комментария после пробела).
 * Концом строки служит `\n`.
 * @param document Записываемый документ.
 * @param output Поток назначения.
 */
inline void write_ini(const IniDocument& document, std::ostream& output) {
    const IniDocument::Parameters& global_parameters = document.get_parameters("");
    detail::write_parameters(global_parameters, output);

    bool block_written = !global_parameters.empty();
    for (const std::string& section : document.get_sections()) {
        if (block_written) {
            output << '\n';
        }
        output << '[' << section << "]\n";
        detail::write_parameters(document.get_parameters(section), output);
        block_written = true;
    }
}

/// Возвращает документ в формате INI; правила записи — см. `write_ini`.
inline std::string to_ini_text(const IniDocument& document) {
    std::ostringstream output;
    write_ini(document, output);
    return output.str();
}

}  // namespace ini_file
