cmake_minimum_required(VERSION 4.1)
project(BoardGamesOOP)

set(CMAKE_CXX_STANDARD 20)

add_executable(BoardGamesOOP main.cpp
        Memory_Game.cpp
        BoardGame_Framework.h
        NumericalBoard.cpp
        NumericalConsoleUI.cpp
        NumericalConsoleUI.h
        Misere_Game.cpp
        Misere_Game.h
        Diamond_Game.cpp
        Diamond_Game.h
        Infinity_Game.cpp
        Infinity_Game.h)
