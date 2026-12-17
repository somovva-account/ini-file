cmake_minimum_required(VERSION 4.0)
project(ini_file VERSION 2.0.0 LANGUAGES CXX)

option(INI_FILE_BUILD_TESTS "Build unit tests" ON)

add_library(ini_file INTERFACE)
add_library(ini_file::ini_file ALIAS ini_file)

target_compile_features(ini_file INTERFACE cxx_std_20)
target_include_directories(ini_file
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

install(DIRECTORY include/ DESTINATION include)

if(INI_FILE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
