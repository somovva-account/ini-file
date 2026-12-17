cmake_minimum_required(VERSION 4.0)
project(test_package LANGUAGES CXX)

find_package(ini_file REQUIRED)

add_executable(example example.cpp)
target_link_libraries(example ini_file::ini_file)