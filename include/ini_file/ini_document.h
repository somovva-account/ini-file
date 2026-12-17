#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ini_file {

namespace detail {

inline bool contains_line_break(std::string_view text) {
    return text.find_first_of("\r\n") != std::string_view::npos;
}

inline bool has_edge_whitespace(std::string_view text) {
    constexpr std::string_view kWhitespace = " \t";
    return !text.empty() &&
           (kWhitespace.find(text.front()) != std::string_view::npos ||
            kWhitespace.find(text.back()) != std::string_view::npos);
}

}  // namespace detail

/**
 * @brief Проверяет, что имя секции читается обратно из файла без изменений.
 * @details Имя не пустое, не содержит перевод строки и `]`, не начинается и не
 * заканчивается пробелом.
 */
inline bool is_valid_section_name(std::string_view name) {
    return !name.empty() && !detail::contains_line_break(name) &&
           name.find(']') == std::string_view::npos &&
           !detail::has_edge_whitespace(name);
}

/**
 * @brief Проверяет, что имя параметра читается обратно из файла без изменений.
 * @details Имя не пустое, не содержит перевод строки и `=`, не начинается с
 * `[`, `;`, `#` и не начинается и не заканчивается пробелом.
 */
inline bool is_valid_parameter_name(std::string_view name) {
    return !name.empty() && !detail::contains_line_break(name) &&
           name.find('=') == std::string_view::npos && name.front() != '[' &&
           name.front() != ';' && name.front() != '#' &&
           !detail::has_edge_whitespace(name);
}

/**
 * @brief Проверяет, что значение параметра читается обратно из файла без
 * изменений.
 * @details Значение не содержит перевод строки, не начинается и не
 * заканчивается пробелом.
 */
inline bool is_valid_parameter_value(std::string_view value) {
    return !detail::contains_line_break(value) &&
           !detail::has_edge_whitespace(value);
}

/**
 * @brief Содержимое INI-файла: параметры вне секций и именованные секции.
 * @details Секции и параметры внутри них упорядочены по имени, поэтому обход и
 * запись файла детерминированы. Имена и значения чувствительны к регистру.
 * Параметры вне секций адресуются пустым именем секции. Класс не
 * потокобезопасен для изменений; одновременное чтение допустимо.
 */
class IniDocument {
   public:
    using Parameters = std::map<std::string, std::string, std::less<>>;

    /// Проверяет наличие секции; параметры вне секций секцией не считаются.
    bool has_section(std::string_view section) const {
        return sections_.find(section) != sections_.end();
    }

    /// Возвращает имена секций по возрастанию.
    std::vector<std::string> get_sections() const {
        std::vector<std::string> names;
        names.reserve(sections_.size());
        for (const auto& [name, parameters] : sections_) {
            names.push_back(name);
        }
        return names;
    }

    /// Проверяет наличие параметра в секции; пустое имя секции означает
    /// параметры вне секций.
    bool has_parameter(std::string_view section, std::string_view name) const {
        return get_value(section, name).has_value();
    }

    /// Возвращает параметры секции по возрастанию имён; для отсутствующей
    /// секции — пустой набор.
    const Parameters& get_parameters(std::string_view section) const {
        if (section.empty()) {
            return global_parameters_;
        }
        const auto it = sections_.find(section);
        return it == sections_.end() ? kNoParameters : it->second;
    }

    /// Возвращает текст значения параметра либо `std::nullopt`, если параметра
    /// нет.
    std::optional<std::string> get_value(std::string_view section,
                                         std::string_view name) const {
        const Parameters& parameters = get_parameters(section);
        const auto it = parameters.find(name);
        if (it == parameters.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    /**
     * @brief Добавляет пустую секцию, если её ещё нет.
     * @return `false`, если имя недопустимо (`is_valid_section_name`).
     */
    bool add_section(std::string_view section) {
        if (!is_valid_section_name(section)) {
            return false;
        }
        sections_.try_emplace(std::string(section));
        return true;
    }

    /**
     * @brief Задаёт значение параметра, создавая секцию при необходимости.
     * @details Пустое имя секции означает параметры вне секций.
     * @return `false`, если имя секции, имя или значение параметра недопустимы;
     * документ при этом не меняется.
     */
    bool set_value(std::string_view section, std::string_view name,
                   std::string_view value) {
        const bool section_is_valid =
            section.empty() || is_valid_section_name(section);
        if (!section_is_valid || !is_valid_parameter_name(name) ||
            !is_valid_parameter_value(value)) {
            return false;
        }
        Parameters& parameters = section.empty()
                                     ? global_parameters_
                                     : sections_[std::string(section)];
        parameters.insert_or_assign(std::string(name), std::string(value));
        return true;
    }

    /// Удаляет параметр; возвращает `false`, если параметра не было.
    bool remove_parameter(std::string_view section, std::string_view name) {
        if (section.empty()) {
            return erase_parameter(global_parameters_, name);
        }
        const auto it = sections_.find(section);
        return it != sections_.end() && erase_parameter(it->second, name);
    }

    /// Удаляет секцию вместе с параметрами; возвращает `false`, если секции не
    /// было.
    bool remove_section(std::string_view section) {
        const auto it = sections_.find(section);
        if (it == sections_.end()) {
            return false;
        }
        sections_.erase(it);
        return true;
    }

    /// Удаляет все секции и параметры.
    void clear() {
        global_parameters_.clear();
        sections_.clear();
    }

    /// Возвращает `true`, если нет ни параметров, ни секций.
    bool empty() const {
        return global_parameters_.empty() && sections_.empty();
    }

    friend bool operator==(const IniDocument& lhs, const IniDocument& rhs) {
        return lhs.global_parameters_ == rhs.global_parameters_ &&
               lhs.sections_ == rhs.sections_;
    }

   private:
    static bool erase_parameter(Parameters& parameters, std::string_view name) {
        const auto it = parameters.find(name);
        if (it == parameters.end()) {
            return false;
        }
        parameters.erase(it);
        return true;
    }

    inline static const Parameters kNoParameters{};

    Parameters global_parameters_;
    std::map<std::string, Parameters, std::less<>> sections_;
};

}  // namespace ini_file
