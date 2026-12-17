#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "ini_file/name_map.h"

namespace ini_file {

namespace detail {

inline bool contains_line_break(std::string_view text) {
    return text.find_first_of("\r\n") != std::string_view::npos;
}

inline bool has_edge_blank(std::string_view text) {
    constexpr std::string_view kBlanks = " \t";
    return !text.empty() && (kBlanks.find(text.front()) != std::string_view::npos ||
                             kBlanks.find(text.back()) != std::string_view::npos);
}

}  // namespace detail

/**
 * @brief Проверяет, что имя секции читается обратно из файла без изменений.
 * @details Имя не пустое, не содержит перевод строки и `]`, не начинается и не
 * заканчивается пробелом или табуляцией.
 */
inline bool is_valid_section_name(std::string_view name) {
    return !name.empty() && !detail::contains_line_break(name) &&
           name.find(']') == std::string_view::npos && !detail::has_edge_blank(name);
}

/**
 * @brief Проверяет, что имя параметра читается обратно из файла без изменений.
 * @details Имя не пустое, не содержит перевод строки и `=`, не начинается с `[`
 * и `;`, не начинается и не заканчивается пробелом или табуляцией.
 */
inline bool is_valid_parameter_name(std::string_view name) {
    return !name.empty() && !detail::contains_line_break(name) &&
           name.find('=') == std::string_view::npos && name.front() != '[' &&
           name.front() != ';' && !detail::has_edge_blank(name);
}

/// Проверяет, что значение параметра можно записать одной строкой: перевода строки нет.
inline bool is_valid_parameter_value(std::string_view value) {
    return !detail::contains_line_break(value);
}

/**
 * @brief Содержимое INI-файла: параметры вне секций и именованные секции.
 * @details Имена секций и параметров сравниваются без учёта регистра ASCII-букв
 * и хранятся в написании первого добавления; обход идёт в порядке добавления.
 * Значения чувствительны к регистру. Параметры вне секций адресуются пустым
 * именем секции. Класс не потокобезопасен для изменений; одновременное чтение
 * допустимо.
 */
class IniDocument {
   public:
    using Parameters = NameMap<std::string>;

    /// Проверяет наличие секции; параметры вне секций секцией не считаются.
    bool has_section(std::string_view section) const { return sections_.find(section) != nullptr; }

    /// Возвращает имена секций в порядке добавления.
    std::vector<std::string> get_sections() const {
        std::vector<std::string> names;
        names.reserve(sections_.size());
        for (const auto& [name, parameters] : sections_) {
            names.push_back(name);
        }
        return names;
    }

    /// Проверяет наличие параметра в секции; пустое имя секции означает параметры вне секций.
    bool has_parameter(std::string_view section, std::string_view name) const {
        return get_parameters(section).find(name) != nullptr;
    }

    /// Возвращает параметры секции в порядке добавления; для отсутствующей секции — пустой набор.
    const Parameters& get_parameters(std::string_view section) const {
        if (section.empty()) {
            return global_parameters_;
        }
        const Parameters* parameters = sections_.find(section);
        return parameters == nullptr ? kNoParameters : *parameters;
    }

    /// Возвращает текст значения параметра либо `std::nullopt`, если параметра нет.
    std::optional<std::string> get_value(std::string_view section, std::string_view name) const {
        const std::string* value = get_parameters(section).find(name);
        if (value == nullptr) {
            return std::nullopt;
        }
        return *value;
    }

    /**
     * @brief Добавляет пустую секцию, если её ещё нет.
     * @return `false`, если имя недопустимо (`is_valid_section_name`).
     */
    bool add_section(std::string_view section) {
        if (!is_valid_section_name(section)) {
            return false;
        }
        sections_.get_or_add(section);
        return true;
    }

    /**
     * @brief Задаёт значение параметра, создавая секцию при необходимости.
     * @details Пустое имя секции означает параметры вне секций. Для существующего
     * параметра заменяется значение, написание имени сохраняется.
     * @return `false`, если имя секции, имя или значение параметра недопустимы;
     * документ при этом не меняется.
     */
    bool set_value(std::string_view section, std::string_view name, std::string_view value) {
        const bool section_is_valid = section.empty() || is_valid_section_name(section);
        if (!section_is_valid || !is_valid_parameter_name(name) ||
            !is_valid_parameter_value(value)) {
            return false;
        }
        Parameters& parameters =
            section.empty() ? global_parameters_ : sections_.get_or_add(section);
        parameters.get_or_add(name) = std::string(value);
        return true;
    }

    /// Удаляет параметр; возвращает `false`, если параметра не было.
    bool remove_parameter(std::string_view section, std::string_view name) {
        if (section.empty()) {
            return global_parameters_.erase(name);
        }
        Parameters* parameters = sections_.find(section);
        return parameters != nullptr && parameters->erase(name);
    }

    /// Удаляет секцию вместе с параметрами; возвращает `false`, если секции не было.
    bool remove_section(std::string_view section) { return sections_.erase(section); }

    /// Удаляет все секции и параметры.
    void clear() {
        global_parameters_.clear();
        sections_.clear();
    }

    /// Возвращает `true`, если нет ни параметров, ни секций.
    bool empty() const { return global_parameters_.empty() && sections_.empty(); }

    /// Документы равны, если содержат одни и те же секции и параметры; порядок не важен.
    friend bool operator==(const IniDocument& lhs, const IniDocument& rhs) {
        return lhs.global_parameters_ == rhs.global_parameters_ && lhs.sections_ == rhs.sections_;
    }

   private:
    inline static const Parameters kNoParameters{};

    Parameters global_parameters_;
    NameMap<Parameters> sections_;
};

}  // namespace ini_file
