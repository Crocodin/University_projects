cmake_minimum_required(VERSION 3.30)
project(no_xor)

set(CMAKE_CXX_STANDARD 20)

add_executable(no_xor App.cpp
        CP.cpp
        CP.h
        TestExtins.cpp
        TestExtins.h
        TestScurt.cpp
        TestScurt.h)
