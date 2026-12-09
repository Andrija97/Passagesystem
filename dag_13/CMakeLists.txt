cmake_minimum_required(VERSION 3.16)
project(passagesystem LANGUAGES C)

# Standardenlig C11 utan kompilatorspecifika tillägg
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Möjlighet att göra varningar till fel: cmake -DPASSAGE_WERROR=ON ...
option(PASSAGE_WERROR "Behandla kompilatorvarningar som fel" OFF)

# Gemensamma varningsflaggor för alla mål
function(passage_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(PASSAGE_WERROR)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(PASSAGE_WERROR)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()

# All logik utom main() ligger i ett bibliotek, så att testerna kan
# länka mot exakt samma kod som programmet.
add_library(passage_core STATIC
    src/card_list.c
    src/input.c
    src/door.c
    src/storage.c
    src/access.c
    src/menu.c
)
target_include_directories(passage_core PUBLIC include)
passage_warnings(passage_core)

# Programmet
add_executable(passagesystem src/main.c)
target_link_libraries(passagesystem PRIVATE passage_core)
passage_warnings(passagesystem)

# Automatiska tester: ctest --test-dir build --output-on-failure
enable_testing()
add_executable(passage_tests
    tests/test_main.c
    tests/test_card_list.c
    tests/test_storage.c
    tests/test_input.c
    tests/test_access.c
)
target_include_directories(passage_tests PRIVATE tests)
target_link_libraries(passage_tests PRIVATE passage_core)
passage_warnings(passage_tests)
add_test(NAME passage_tests COMMAND passage_tests
         WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
