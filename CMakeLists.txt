cmake_minimum_required(VERSION 3.16)
project(souffle VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)

# Avertissements stricts : le code doit compiler sans aucun warning (voir CONTRIBUTING.md).
set(SOUFFLE_WARNINGS -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion)

option(SOUFFLE_SANITIZERS "Compiler avec AddressSanitizer et UBSan" OFF)
if(SOUFFLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_subdirectory(firmware)
add_subdirectory(gateway)
