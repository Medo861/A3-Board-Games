#include <iostream>
#include <memory>
#include <limits>
#include "BoardGame_Framework.h"
#include "Memory_Game.h"
#include "NumericalBoard.h"
#include "NumericalConsoleUI.h"

int main() {
    int choice;
    while (true) {
        std::cout << "\n====================================\n"
                  << "      Tic Tac Toe Games     \n"
                  << "====================================\n"
                  << "1. Numerical Tic-Tac-Toe (Game 9)\n"
                  << "2. Memory Tic-Tac-Toe (Game 13)\n"
                  << "0. Exit\n"
                  << "Enter your choice: ";

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Try again.\n";
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
            case 1: {
                auto ui = std::make_shared<NumericalConsoleUI>();
                auto board = std::make_shared<NumericalBoard>();
                auto players = ui->setup_players();
                bgf::GameEngine<int> engine(board, players, ui);
                engine.run();
                break;
            }
            case 2: {
                auto ui = std::make_shared<MemoryConsoleUI>();
                auto board = std::make_shared<MemoryBoard>('#');
                auto players = ui->setup_players();
                bgf::GameEngine<char> engine(board, players, ui);
                engine.run();
                break;
            }
            default:
                std::cout << "Invalid choice. Please select a valid option.\n";
        }
    }
    return 0;
}