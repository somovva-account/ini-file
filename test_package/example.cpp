#include <iostream>
#include "ini_file.hpp"

int main() {
    // Create INI file instance
    ini_file::IniFile config;

    // Set configuration values
    config.set_value("database", "host", "localhost");
    config.set_value("database", "port", 5432);
    config.set_value("app.settings", "debug", true);
    config.set_value("app.settings", "timeout", 30.5);
    config.set_value("app.features", "advanced_mode", false);

    // Save configuration to file
    config.save("app_config.ini");

    // Load configuration from file
    ini_file::IniFile loaded_config("app_config.ini");

    // Retrieve and display values
    auto host = loaded_config.get_value<std::string>("database", "host");
    auto port = loaded_config.get_value<int>("database", "port");
    auto debug = loaded_config.get_value<bool>("app.settings", "debug");
    auto timeout = loaded_config.get_value<double>("app.settings", "timeout");
    auto advanced_mode = loaded_config.get_value<bool>("app.features", "advanced_mode");

    std::cout << "=== Application Configuration ===" << std::endl;
    std::cout << "Database Host: " << (host ? host.value() : "N/A") << std::endl;
    std::cout << "Database Port: " << (port ? std::to_string(port.value()) : "N/A") << std::endl;
    std::cout << "Debug Mode: " << (debug ? (debug.value() ? "enabled" : "disabled") : "N/A") << std::endl;
    std::cout << "Timeout: " << (timeout ? std::to_string(timeout.value()) : "N/A") << std::endl;
    std::cout << "Advanced Mode: " << (advanced_mode ? (advanced_mode.value() ? "enabled" : "disabled") : "N/A") << std::endl;

    // Display sections
    auto sections = loaded_config.get_sections();
    std::cout << "\n=== Sections ===" << std::endl;
    for (const auto& section : sections) {
        std::cout << "Section: " << section << std::endl;
    }

    return 0;
}