cmake_minimum_required(VERSION 3.16)
project(task2_string_oop CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/W4 /utf-8)
else ()
    add_compile_options(-Wall -Wextra -pedantic)
endif ()

add_executable(task2_string
        main.cpp
        mystring.cpp
        mystring.h)
