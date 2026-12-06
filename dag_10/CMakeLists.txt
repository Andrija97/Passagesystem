cmake_minimum_required(VERSION 3.16)
project(passagesystem LANGUAGES C)

# Standardenlig C11 utan kompilatorspecifika tillägg
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Möjlighet att göra varningar till fel: cmake -DPASSAGE_WERROR=ON ...
option(PASSAGE_WERROR "Behandla kompilatorvarningar som fel" OFF)

add_executable(passagesystem
    src/main.c
    src/card_list.c
    src/input.c
    src/door.c
    src/storage.c
)

target_include_directories(passagesystem PRIVATE include)

# Kompilatorvarningar (GCC/Clang respektive MSVC)
if(MSVC)
    target_compile_options(passagesystem PRIVATE /W4)
    if(PASSAGE_WERROR)
        target_compile_options(passagesystem PRIVATE /WX)
    endif()
else()
    target_compile_options(passagesystem PRIVATE -Wall -Wextra -Wpedantic)
    if(PASSAGE_WERROR)
        target_compile_options(passagesystem PRIVATE -Werror)
    endif()
endif()
