cmake_minimum_required(VERSION 3.20)
project(A3_Board_Games)

set(CMAKE_CXX_STANDARD 17)

add_executable(A3_Board_Games
        main.cpp
        Memory_Game.cpp
        NumericalBoard.cpp
        NumericalConsoleUI.cpp
)
