#pragma once

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "ini_file/ini_document.h"
#include "ini_file/ini_parser.h"
#include "ini_file/ini_value.h"
#include "ini_file/ini_writer.h"

namespace ini_file {

/**
 * @brief INI-файл: загрузка, типизированный доступ к параметрам и сохранение.
 * @details Хранит документ (`IniDocument`), путь к файлу и строки, пропущенные
 * при разборе. Параметры вне секций адресуются пустым именем секции. Класс не
 * потокобезопасен для изменений; одновременное чтение допустимо.
 * Правила чтения по умолчанию совпадают с Windows (см. `ParseOptions`).
 * Сохранение переписывает файл целиком: комментарии и порядок строк
 * исходного файла не сохраняются.
 */
class IniFile {
   public:
    IniFile() = default;

    /**
     * @brief Загружает файл; при неудаче объект остаётся пустым и `is_loaded()`
     * возвращает `false`.
     * @param file_name Путь к файлу.
     * @param options Настройки разбора, сохраняются для `load` и `reload`.
     */
    explicit IniFile(const std::filesystem::path& file_name,
                     const ParseOptions& options = {})
        : parse_options_(options) {
        load(file_name);
    }

    /// Задаёт настройки разбора для последующих `load`, `reload` и
    /// `load_from_string`.
    void set_parse_options(const ParseOptions& options) {
        parse_options_ = options;
    }

    /**
     * @brief Загружает и разбирает файл, запоминая его путь.
     * @details Содержимое объекта заменяется только при успешном чтении; при
     * неудаче прежнее содержимое сохраняется, `is_loaded()` возвращает `false`.
     * @return `false`, если файл не открывается или чтение прервано ошибкой.
     */
    bool load(const std::filesystem::path& file_name) {
        file_name_ = file_name;
        return read_file(file_name);
    }

    /// Повторно читает файл, загруженный последним; `false`, если путь не задан
    /// или чтение не удалось.
    bool reload() { return !file_name_.empty() && read_file(file_name_); }

    /**
     * @brief Заменяет содержимое объекта разобранным текстом.
     * @details Связь с файлом разрывается: путь очищается, `save()` без имени
     * возвращает `false`.
     */
    void load_from_string(std::string_view text) {
        file_name_.clear();
        accept(parse_ini(text, parse_options_));
    }

    /**
     * @brief Сохраняет содержимое в файл.
     * @details Запись идёт во временный файл рядом с целевым, который затем
     * заменяет целевой: при сбое прежний файл остаётся нетронутым.
     * @param file_name Путь назначения; пустой путь означает файл, загруженный
     * последним.
     * @return `false`, если путь не определён или запись не удалась.
     */
    bool save(const std::filesystem::path& file_name = {}) const {
        const std::filesystem::path& target =
            file_name.empty() ? file_name_ : file_name;
        if (target.empty()) {
            return false;
        }
        std::filesystem::path temporary = target;
        temporary += ".tmp";
        if (!write_file(temporary)) {
            remove_quietly(temporary);
            return false;
        }
        std::error_code error;
        std::filesystem::rename(temporary, target, error);
        if (error) {
            remove_quietly(temporary);
            return false;
        }
        return true;
    }

    /// Возвращает содержимое в формате INI.
    std::string to_string() const { return to_ini_text(document_); }

    bool has_section(std::string_view section) const {
        return document_.has_section(section);
    }

    std::vector<std::string> get_sections() const {
        return document_.get_sections();
    }

    bool has_parameter(std::string_view section,
                       std::string_view parameter) const {
        return document_.has_parameter(section, parameter);
    }

    /// Возвращает имена параметров секции в порядке добавления; пустое имя
    /// секции — параметры вне секций.
    std::vector<std::string> get_parameters(
        std::string_view section = "") const {
        std::vector<std::string> names;
        for (const auto& [name, value] : document_.get_parameters(section)) {
            names.push_back(name);
        }
        return names;
    }

    /// Возвращает параметры секции в виде «имя — текст значения».
    IniDocument::Parameters get_section_parameters(
        std::string_view section) const {
        return document_.get_parameters(section);
    }

    /**
     * @brief Возвращает значение параметра, преобразованное в тип `T`.
     * @tparam T Тип по правилам `parse_value`.
     * @return Значение либо `std::nullopt`, если параметра нет или его текст не
     * является значением типа `T`.
     */
    template <typename T>
    std::optional<T> get_value(std::string_view section,
                               std::string_view parameter) const {
        const std::optional<std::string> text =
            document_.get_value(section, parameter);
        if (!text) {
            return std::nullopt;
        }
        return parse_value<T>(*text);
    }

    /**
     * @brief Задаёт значение параметра, создавая секцию при необходимости.
     * @tparam T Тип по правилам `format_value`.
     * @return `false`, если имя секции, имя или значение параметра недопустимы
     * для записи в файл (см. `IniDocument::set_value`); содержимое при этом не
     * меняется.
     */
    template <typename T>
    bool set_value(std::string_view section, std::string_view parameter,
                   const T& value) {
        return document_.set_value(section, parameter, format_value(value));
    }

    bool remove_parameter(std::string_view section,
                          std::string_view parameter) {
        return document_.remove_parameter(section, parameter);
    }

    bool remove_section(std::string_view section) {
        return document_.remove_section(section);
    }

    /// Удаляет содержимое, путь к файлу и список пропущенных строк.
    void clear() {
        document_.clear();
        issues_.clear();
        file_name_.clear();
        loaded_ = false;
    }

    /// Возвращает `true`, если содержимое получено последней успешной
    /// загрузкой.
    bool is_loaded() const { return loaded_; }

    const std::filesystem::path& get_filename() const { return file_name_; }

    /// Возвращает строки, пропущенные при последнем разборе.
    const std::vector<ParseIssue>& get_parse_issues() const { return issues_; }

   private:
    bool read_file(const std::filesystem::path& file_name) {
        std::ifstream input(file_name, std::ios::binary);
        if (!input.is_open()) {
            loaded_ = false;
            return false;
        }
        ParseResult result = parse_ini(input, parse_options_);
        if (input.bad()) {
            loaded_ = false;
            return false;
        }
        accept(std::move(result));
        return true;
    }

    void accept(ParseResult result) {
        document_ = std::move(result.document);
        issues_ = std::move(result.issues);
        loaded_ = true;
    }

    bool write_file(const std::filesystem::path& file_name) const {
        std::ofstream output(file_name, std::ios::binary | std::ios::trunc);
        if (!output.is_open()) {
            return false;
        }
        write_ini(document_, output);
        output.flush();
        return output.good();
    }

    static void remove_quietly(const std::filesystem::path& file_name) {
        std::error_code ignored;  // Основная причина сбоя уже известна: сбой
                                  // очистки её не заменяет.
        std::filesystem::remove(file_name, ignored);
    }

    IniDocument document_;
    std::vector<ParseIssue> issues_;
    std::filesystem::path file_name_;
    ParseOptions parse_options_;
    bool loaded_ = false;
};

}  // namespace ini_file
