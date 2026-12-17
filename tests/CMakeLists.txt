find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(ini_file_tests
    tst_ini_document.cpp
    tst_ini_file.cpp
    tst_ini_parser.cpp
    tst_ini_value.cpp
    tst_ini_writer.cpp
    tst_name_map.cpp
)

target_include_directories(ini_file_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(ini_file_tests
    PRIVATE
        ini_file::ini_file
        GTest::gmock
        GTest::gtest_main
)

if(MSVC)
    target_compile_options(ini_file_tests PRIVATE /W4 /WX /permissive-)
else()
    target_compile_options(ini_file_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

gtest_discover_tests(ini_file_tests)
