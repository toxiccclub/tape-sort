cmake_minimum_required(VERSION 3.16)
project(tape_sort LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(tape_lib
    src/file_tape.cpp
    src/tape_config.cpp
    src/tape_sorter.cpp
)

target_include_directories(tape_lib PUBLIC include)

add_executable(tape_sort src/main.cpp)
target_link_libraries(tape_sort PRIVATE tape_lib)

add_executable(tape_sort_tests tests/test_tape_sort.cpp)
target_link_libraries(tape_sort_tests PRIVATE tape_lib)