#include "NumericalConsoleUI.h"
#include <iostream>
#include <limits>

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    std::cout << "\n     0   1   2\n";
    std::cout << "   +---+---+---+\n";
    for (int i = 0; i < 3; ++i) {
        std::cout << " " << i << " |";
        for (int j = 0; j < 3; ++j) {
            if (matrix[i][j] == 0) std::cout << "   |";
            else                   std::cout << " " << matrix[i][j] << " |";
        }
        std::cout << "\n   +---+---+---+\n";
    }
    std::cout << std::endl;
}

bgf::PlayerType NumericalConsoleUI::choose_player_type(const std::string& label) {
    std::cout << "Choose " << label << " type:\n"
              << "1. Human\n"
              << "2. Random Computer\n> ";
    int choice = 1;
    while (!(std::cin >> choice) || choice < 1 || choice > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1 or 2: ";
    }
    return choice == 2 ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = choose_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player 1 (odd numbers)", 1),
        create_player("Player 2 (even numbers)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    bool odd = (player.get_symbol() % 2 == 1);
    int x, y, num;

    std::cout << "\n" << player.get_name() << " - your numbers: "
              << (odd ? "1, 3, 5, 7, 9" : "2, 4, 6, 8") << "\n"
              << "Enter row, column (0 to 2) and number: ";

    while (!(std::cin >> x >> y >> num) || x < 0 || x > 2 || y < 0 || y > 2
           || num < 1 || num > 9 || (num % 2 == 1) != odd) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row, column (0-2) and one of your numbers: ";
    }

    return bgf::Move<int>(x, y, num);
}
