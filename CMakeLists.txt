cmake_minimum_required(VERSION 4.1)
project(Games)

set(CMAKE_CXX_STANDARD 20)

add_executable(Games main.cpp
        NumericalBoard.cpp
        NumericalConsoleUI.cpp
        NumericalBoard.h
        NumericalConsoleUI.h
        BoardGame_Framework.h)
