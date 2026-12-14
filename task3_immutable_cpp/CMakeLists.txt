cmake_minimum_required(VERSION 3.16)
project(task3_string_immutable CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/W4 /utf-8)
else ()
    add_compile_options(-Wall -Wextra -pedantic)
endif ()

# Для честного замера собирайте в Release (в CLion: Settings | Build | CMake -> профиль Release).
add_executable(task3_string
        main.cpp
        immutable_string.cpp
        immutable_string.h
        mutable_string.cpp
        mutable_string.h)
