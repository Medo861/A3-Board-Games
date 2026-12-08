cmake_minimum_required(VERSION 4.1)
project(BoardGamesOOP)

set(CMAKE_CXX_STANDARD 20)

add_executable(BoardGamesOOP main.cpp
        Memory_Game.cpp
        BoardGame_Framework.h
        NumericalBoard.cpp
        NumericalConsoleUI.cpp
        NumericalConsoleUI.h)
