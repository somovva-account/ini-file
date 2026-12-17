find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(ini_file_tests test_ini_file.cpp)

target_link_libraries(ini_file_tests
    PRIVATE
        ini_file::ini_file
        GTest::gtest
        GTest::gtest_main
)

gtest_discover_tests(ini_file_tests)