#pragma once

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>

namespace ini_file::support {

/**
 * @brief Каталог теста: создаётся пустым в конструкторе и удаляется в
 * деструкторе.
 * @details Имя каталога строится из полного имени текущего теста, поэтому
 * тесты не мешают друг другу. Файлы пишутся и читаются побайтно, без
 * преобразования переводов строк.
 */
class TempDirectory {
   public:
    TempDirectory() : path_(MakePath()) {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        std::filesystem::create_directories(path_, error);
        EXPECT_FALSE(error)
            << "cannot create " << path_ << ": " << error.message();
    }

    TempDirectory(const TempDirectory&) = delete;
    TempDirectory& operator=(const TempDirectory&) = delete;

    ~TempDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        EXPECT_FALSE(error)
            << "cannot remove " << path_ << ": " << error.message();
    }

    std::filesystem::path PathOf(std::string_view file_name) const {
        return path_ / file_name;
    }

    std::filesystem::path WriteFile(std::string_view file_name,
                                    std::string_view content) const {
        const std::filesystem::path path = PathOf(file_name);
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        output.write(content.data(),
                     static_cast<std::streamsize>(content.size()));
        EXPECT_TRUE(output.good()) << "cannot write " << path;
        return path;
    }

    std::string ReadFile(std::string_view file_name) const {
        std::ifstream input(PathOf(file_name), std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(input),
                           std::istreambuf_iterator<char>());
    }

   private:
    static std::filesystem::path MakePath() {
        const auto* info =
            ::testing::UnitTest::GetInstance()->current_test_info();
        std::string name =
            std::string(info->test_suite_name()) + "." + info->name();
        for (char& c : name) {
            if (c == '/') {
                c = '_';
            }
        }
        return std::filesystem::temp_directory_path() / "ini_file_tests" / name;
    }

    std::filesystem::path path_;
};

}  // namespace ini_file::support
