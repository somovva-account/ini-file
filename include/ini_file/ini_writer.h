#pragma once

#include <ostream>
#include <sstream>
#include <string>

#include "ini_file/ini_document.h"

namespace ini_file {

namespace detail {

inline void write_parameters(const IniDocument::Parameters& parameters,
                             std::ostream& output) {
    for (const auto& [name, value] : parameters) {
        output << name << '=' << value << '\n';
    }
}

}  // namespace detail

/**
 * @brief Записывает документ в поток в формате INI.
 * @details Сначала идут параметры вне секций, затем секции по возрастанию имён;
 * блоки разделены пустой строкой. Пустая секция записывается заголовком.
 * Каждый параметр записывается строкой `имя=значение`.
 * @param document Записываемый документ.
 * @param output Поток назначения.
 */
inline void write_ini(const IniDocument& document, std::ostream& output) {
    const IniDocument::Parameters& global_parameters =
        document.get_parameters("");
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
