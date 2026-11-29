cmake_minimum_required(VERSION 3.16)
project(passagesystem LANGUAGES C)

# Standardenlig C11 utan kompilatorspecifika tillägg
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(passagesystem
    src/main.c
    src/card_list.c
    src/input.c
    src/door.c
)

target_include_directories(passagesystem PRIVATE include)

# Aktivera kompilatorvarningar
target_compile_options(passagesystem PRIVATE -Wall)
