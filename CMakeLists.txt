cmake_minimum_required(VERSION 4.0)
project(ini_file VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(INI_FILE_BUILD_TESTS "Build tests" ON)

add_subdirectory(src)

if(INI_FILE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()