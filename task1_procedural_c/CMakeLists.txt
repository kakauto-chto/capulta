cmake_minimum_required(VERSION 3.16)
project(task1_string_procedural C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/W4 /utf-8)
else ()
    add_compile_options(-Wall -Wextra -pedantic)
endif ()

add_executable(task1_string
        main.c
        mystring.c
        mystring.h)
