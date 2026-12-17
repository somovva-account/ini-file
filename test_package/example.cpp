#include <iostream>

#include "ini_file/ini_file.h"

int main() {
    ini_file::IniFile config;
    config.set_value("database", "host", "localhost");
    config.set_value("database", "port", 5432);
    config.set_value("app.settings", "debug", true);

    ini_file::IniFile loaded;
    loaded.load_from_string(config.to_string());

    const auto host = loaded.get_value<std::string>("database", "host");
    const auto port = loaded.get_value<int>("database", "port");
    const auto debug = loaded.get_value<bool>("app.settings", "debug");

    if (!host || !port || !debug || *host != "localhost" || *port != 5432 ||
        !*debug) {
        std::cerr << "ini_file round trip failed\n";
        return 1;
    }
    std::cout << "ini_file works: " << *host << ':' << *port << '\n';
    return 0;
}
