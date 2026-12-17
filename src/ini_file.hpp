#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <optional>
#include <memory>
#include <type_traits>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>

namespace ini_file {

class IniFile {
public:
    IniFile() = default;
    explicit IniFile(const std::string& filename) {
        load(filename);
    }

    // File operations
    bool load(const std::string& filename) {
        filename_ = filename;
        return parse_file(filename);
    }

    bool reload() {
        if (filename_.empty()) {
            return false;
        }
        return parse_file(filename_);
    }

    bool save(const std::string& filename = "") const {
        std::string save_filename = filename.empty() ? filename_ : filename;
        if (save_filename.empty()) {
            return false;
        }

        std::ofstream file(save_filename);
        if (!file.is_open()) {
            return false;
        }

        try {
            // Save global parameters
            for (const auto& [key, value] : global_parameters_) {
                file << key << "=" << value << "\n";
            }

            // Save sections
            for (const auto& [section_name, parameters] : sections_) {
                if (!parameters.empty()) {
                    file << "[" << section_name << "]\n";
                    for (const auto& [param_name, value] : parameters) {
                        file << param_name << "=" << value << "\n";
                    }
                }
            }

            file.close();
            return true;
        }
        catch (const std::exception&) {
            return false;
        }
    }

    // Section operations
    bool has_section(const std::string& section) const {
        return sections_.find(section) != sections_.end();
    }

    std::vector<std::string> get_sections() const {
        std::vector<std::string> sections;
        for (const auto& [section_name, _] : sections_) {
            sections.push_back(section_name);
        }
        return sections;
    }

    // Parameter operations
    bool has_parameter(const std::string& section, const std::string& parameter) const {
        if (section.empty()) {
            return global_parameters_.find(parameter) != global_parameters_.end();
        } else {
            auto section_it = sections_.find(section);
            if (section_it == sections_.end()) {
                return false;
            }
            return section_it->second.find(parameter) != section_it->second.end();
        }
    }

    std::vector<std::string> get_parameters(const std::string& section = "") const {
        std::vector<std::string> parameters;

        if (section.empty()) {
            for (const auto& [param_name, _] : global_parameters_) {
                parameters.push_back(param_name);
            }
        } else {
            auto section_it = sections_.find(section);
            if (section_it != sections_.end()) {
                for (const auto& [param_name, _] : section_it->second) {
                    parameters.push_back(param_name);
                }
            }
        }

        return parameters;
    }

    template<typename T>
    std::optional<T> get_value(const std::string& section, const std::string& parameter) const {
        try {
            std::string value;

            if (section.empty()) {
                // Global parameter
                auto it = global_parameters_.find(parameter);
                if (it == global_parameters_.end()) {
                    return std::nullopt;
                }
                value = it->second;
            } else {
                // Section parameter
                auto section_it = sections_.find(section);
                if (section_it == sections_.end()) {
                    return std::nullopt;
                }
                auto param_it = section_it->second.find(parameter);
                if (param_it == section_it->second.end()) {
                    return std::nullopt;
                }
                value = param_it->second;
            }

            return convert_value<T>(value);
        }
        catch (const std::exception&) {
            return std::nullopt;
        }
    }

    template<typename T>
    bool set_value(const std::string& section, const std::string& parameter, const T& value) {
        try {
            std::string string_value = convert_to_string(value);

            if (section.empty()) {
                global_parameters_[parameter] = string_value;
            } else {
                sections_[section][parameter] = string_value;
            }

            return true;
        }
        catch (const std::exception&) {
            return false;
        }
    }

    // Get all parameters from section
    std::unordered_map<std::string, std::string> get_section_parameters(const std::string& section) const {
        auto section_it = sections_.find(section);
        if (section_it == sections_.end()) {
            return {};
        }
        return section_it->second;
    }

    // Utility functions
    void clear() {
        global_parameters_.clear();
        sections_.clear();
        filename_.clear();
        loaded_ = false;
    }

    bool is_loaded() const { return loaded_; }
    const std::string& get_filename() const { return filename_; }

private:
    std::string filename_;
    std::unordered_map<std::string, std::string> global_parameters_;
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> sections_;
    bool loaded_ = false;

    // Parsing utilities
    bool parse_file(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            loaded_ = false;
            return false;
        }

        global_parameters_.clear();
        sections_.clear();

        std::string current_section;
        std::string line;
        int line_number = 0;

        try {
            while (std::getline(file, line)) {
                ++line_number;
                std::string trimmed_line = trim(line);

                // Skip empty lines and comments
                if (trimmed_line.empty() || is_comment(trimmed_line)) {
                    continue;
                }

                // Check for section
                if (trimmed_line.front() == '[' && trimmed_line.back() == ']') {
                    current_section = trim(trimmed_line.substr(1, trimmed_line.length() - 2));
                    continue;
                }

                // Parse key-value pair
                size_t equals_pos = trimmed_line.find('=');
                if (equals_pos == std::string::npos) {
                    continue; // Skip invalid lines
                }

                std::string key = trim(trimmed_line.substr(0, equals_pos));
                std::string value = trim(trimmed_line.substr(equals_pos + 1));

                if (key.empty()) {
                    continue; // Skip lines with empty key
                }

                if (current_section.empty()) {
                    global_parameters_[key] = value;
                } else {
                    sections_[current_section][key] = value;
                }
            }

            file.close();
            loaded_ = true;
            return true;
        }
        catch (const std::exception&) {
            loaded_ = false;
            return false;
        }
    }

    std::string trim(const std::string& str) const {
        auto start = str.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) {
            return "";
        }
        auto end = str.find_last_not_of(" \t\r\n");
        return str.substr(start, end - start + 1);
    }

    bool is_comment(const std::string& line) const {
        return !line.empty() && (line[0] == ';' || line[0] == '#');
    }

    // Type conversion
    template<typename T>
    T convert_value(const std::string& value) const;

    template<typename T>
    std::string convert_to_string(const T& value) const;
};

// Template specialization for different types
template<>
inline std::string IniFile::convert_value<std::string>(const std::string& value) const {
    return value;
}

template<>
inline int IniFile::convert_value<int>(const std::string& value) const {
    return std::stoi(value);
}

template<>
inline long IniFile::convert_value<long>(const std::string& value) const {
    return std::stol(value);
}

template<>
inline float IniFile::convert_value<float>(const std::string& value) const {
    return std::stof(value);
}

template<>
inline double IniFile::convert_value<double>(const std::string& value) const {
    return std::stod(value);
}

template<>
inline bool IniFile::convert_value<bool>(const std::string& value) const {
    std::string lower_value = value;
    std::transform(lower_value.begin(), lower_value.end(), lower_value.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    if (lower_value == "true" || lower_value == "1" || lower_value == "yes" || lower_value == "on") {
        return true;
    }
    if (lower_value == "false" || lower_value == "0" || lower_value == "no" || lower_value == "off") {
        return false;
    }
    throw std::invalid_argument("Cannot convert value to bool: " + value);
}

// For enum class
template<typename T>
inline T IniFile::convert_value(const std::string& value) const {
    if constexpr (std::is_enum_v<T>) {
        using underlying_type = std::underlying_type_t<T>;
        return static_cast<T>(convert_value<underlying_type>(value));
    } else {
        static_assert(sizeof(T) == 0, "Unsupported type for INI library");
    }
}

// Convert to string implementations
template<>
inline std::string IniFile::convert_to_string<std::string>(const std::string& value) const {
    return value;
}

template<>
inline std::string IniFile::convert_to_string<bool>(const bool& value) const {
    return value ? "true" : "false";
}

template <typename T>
inline std::string IniFile::convert_to_string(const T& value) const {
    if constexpr (std::is_convertible_v<T, std::string_view>) {
        return std::string(value);
    } else if constexpr (std::is_enum_v<T>) {
        return std::to_string(static_cast<std::underlying_type_t<T>>(value));
    } else {
        return std::to_string(value);
    }
}

} // namespace ini_file