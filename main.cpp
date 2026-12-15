#include <iostream>
#include <memory>
#include <limits>
#include "BoardGame_Framework.h"
#include "Memory_Game.h"
#include "NumericalBoard.h"
#include "NumericalConsoleUI.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "Infinity_Game.h"
#include "4x4tictactoe.h"
#include "5x5tictactoe.h"
#include "FourInRow_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "word_tictactoe.h"

int main() {
    int choice;
    while (true) {
        std::cout << "\n========================================\n"
                  << "            FCAI Board Games            \n"
                  << "========================================\n"
                  << "1. Numerical Tic-Tac-Toe (Game 9)\n"
                  << "2. Memory Tic-Tac-Toe (Game 13)\n"
                  << "3. Misere Tic-Tac-Toe (Game 5)\n"
                  << "4. Diamond Tic-Tac-Toe (Game 6)\n"
                  << "5. Infinity Tic-Tac-Toe (Game 11)\n"
                  << "6. 4x4 Tic-Tac-Toe\n"
                  << "7. 5x5 Tic-Tac-Toe\n"
                  << "8. Four-in-a-Row\n"
                  << "9. Pyramid Tic-Tac-Toe\n"
                  << "10. SUS Game\n"
                  << "11. Word Tic-Tac-Toe\n"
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
            case 3: {
                auto ui = std::make_shared<MisereConsoleUI>();
                auto board = std::make_shared<MisereBoard>();
                auto players = ui->setup_players();
                bgf::GameEngine<char> engine(board, players, ui);
                engine.run();
                break;
            }
            case 4: {
                auto ui = std::make_shared<DiamondConsoleUI>();
                auto board = std::make_shared<DiamondBoard>();
                auto players = ui->setup_players();
                bgf::GameEngine<char> engine(board, players, ui);
                engine.run();
                break;
            }
            case 5: {
                auto ui = std::make_shared<InfinityConsoleUI>();
                auto board = std::make_shared<InfinityBoard>();
                auto players = ui->setup_players();
                bgf::GameEngine<char> engine(board, players, ui);
                engine.run();
                break;
            }
            case 6: {
                auto ui = std::make_shared<FourByFourConsoleUI>();
                auto board = std::make_shared<FourByFourBoard>();
                auto players = ui->setup_players();
                bgf::GameEngine<char> engine(board, players, ui);
                engine.run();
                break;
            }
            case 7: {
                auto ui = std::make_shared<XO5ConsoleUI>();
                auto board = std::make_shared<XO5Board>();
                auto players = ui->setup_players();
                bgf::GameEngine<char> engine(board, players, ui);
                engine.run();
                break;
            }
            case 8: {
                auto ui = std::make_shared<FourInRowConsoleUI>();
                auto board = std::make_shared<FourInRowBoard>();
                auto players = ui->setup_players();
                bgf::GameEngine<char> engine(board, players, ui);
                engine.run();
                break;
            }
            case 9: {
                auto ui = std::make_shared<PyramidConsoleUI>();
                auto board = std::make_shared<PyramidBoard>();
                auto players = ui->setup_players();
                bgf::GameEngine<char> engine(board, players, ui);
                engine.run();
                break;
            }
            case 10: {
                auto ui = std::make_shared<SUSConsoleUI>();
                auto board = std::make_shared<SUSBoard>();
                auto players = ui->setup_players();
                bgf::GameEngine<char> engine(board, players, ui);
                engine.run();
                break;
            }
            case 11: {
                auto ui = std::make_shared<WordConsoleUI>();
                auto board = std::make_shared<WordBoard>();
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