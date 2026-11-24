cmake_minimum_required(VERSION 3.16)
project(passagesystem LANGUAGES C)


set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(passagesystem src/main.c)

# Aktivera kompilatorvarningar
target_compile_options(passagesystem PRIVATE -Wall)
