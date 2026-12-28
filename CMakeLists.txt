cmake_minimum_required(VERSION 3.28)
project(my_project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(app main.cc)
add_executable(app_old main_old.cc)

target_compile_options(app PRIVATE -Wall -Wextra)
target_compile_options(app_old PRIVATE -Wall -Wextra)
# target_compile_definitions(app PRIVATE SUDOKU_DEBUG)
# target_compile_definitions(app_old PRIVATE SUDOKU_DEBUG)
