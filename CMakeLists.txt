cmake_minimum_required(VERSION 3.21)
project(vm C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(WRITE "${CMAKE_BINARY_DIR}/.gitignore" "*\n")

# 整个项目的编译警告选项
add_library(project_warnings INTERFACE)
target_compile_options(project_warnings INTERFACE
    -Wall -Wextra -Wswitch-enum -Wconversion -Wshadow -Wpedantic -g)

add_subdirectory(vm)
add_subdirectory(app)
