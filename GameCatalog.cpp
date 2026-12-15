#include "GameCatalog.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "Infinity_Game.h"
#include "NumericalBoard.h"
#include "Memory_Game.h"
#include "4x4tictactoe.h"
#include "5x5tictactoe.h"
#include "FourInRow_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "word_tictactoe.h"
#include <cstdlib>

namespace {

template <typename T, typename SmartPlayer>
std::shared_ptr<bgf::Player<T>> make_player(const std::string& name, T symbol, bgf::PlayerType type) {
    if (type == bgf::PlayerType::RANDOM) {
        return std::make_shared<bgf::RandomPlayer<T>>(name, symbol);
    }
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<SmartPlayer>(name, symbol);
    }
    return std::make_shared<bgf::Player<T>>(name, symbol, bgf::PlayerType::HUMAN);
}

template <typename T, typename BoardType, typename SmartPlayer>
std::unique_ptr<Session<T>> build(std::shared_ptr<BoardType> board, T symbol1, T symbol2,
    const std::string& name1, const std::string& name2,
    bgf::PlayerType first, bgf::PlayerType second, InputMode mode) {
    std::array<std::shared_ptr<bgf::Player<T>>, 2> players = {
        make_player<T, SmartPlayer>(name1, symbol1, first),
        make_player<T, SmartPlayer>(name2, symbol2, second)
    };
    return std::make_unique<Session<T>>(board, players, mode);
}

std::vector<char> letters_from_a_to_z(const bgf::Board<char>&, const bgf::Player<char>&) {
    std::vector<char> result;
    for (char letter = 'A'; letter <= 'Z'; ++letter) {
        result.push_back(letter);
    }
    return result;
}

std::vector<char> letters_s_and_u(const bgf::Board<char>&, const bgf::Player<char>&) {
    return { 'S', 'U' };
}

std::vector<int> unused_numbers(const bgf::Board<int>& board, const bgf::Player<int>& player) {
    std::vector<int> result;
    std::vector<std::vector<int>> cells = board.get_display_matrix();

    for (int number = (player.get_symbol() % 2 == 1) ? 1 : 2; number <= 9; number += 2) {
        bool used = false;
        for (const auto& row : cells) {
            for (int value : row) {
                if (value == number) used = true;
            }
        }
        if (!used) result.push_back(number);
    }
    return result;
}

std::string sus_scores(const bgf::Board<char>& board) {
    const SUSBoard& sus = dynamic_cast<const SUSBoard&>(board);
    return "Score X: " + std::to_string(sus.get_score(0)) + "  O: " + std::to_string(sus.get_score(1));
}

bool inside_diamond(int r, int c) {
    return std::abs(r - 3) + std::abs(c - 3) <= 3;
}

}

const std::vector<GameInfo>& game_list() {
    static const std::vector<GameInfo> games = {
        { "Misere Tic-Tac-Toe", true },
        { "Diamond Tic-Tac-Toe", true },
        { "Infinity Tic-Tac-Toe", false },
        { "Numerical Tic-Tac-Toe", false },
        { "Memory Tic-Tac-Toe", false },
        { "4x4 Tic-Tac-Toe", true },
        { "5x5 Tic-Tac-Toe", true },
        { "Four in a Row", false },
        { "Pyramid Tic-Tac-Toe", false },
        { "SUS", false },
        { "Word Tic-Tac-Toe", true }
    };
    return games;
}

std::unique_ptr<SessionBase> create_session(int game_index, bgf::PlayerType first, bgf::PlayerType second) {
    switch (game_index) {
    case 0: {
        return build<char, MisereBoard, MisereMinimaxPlayer>(
            std::make_shared<MisereBoard>(), 'X', 'O', "Player X", "Player O",
            first, second, InputMode::CELL);
    }
    case 1: {
        auto session = build<char, DiamondBoard, DiamondSmartPlayer>(
            std::make_shared<DiamondBoard>(), 'X', 'O', "Player X", "Player O",
            first, second, InputMode::CELL);
        session->set_exists(inside_diamond);
        return session;
    }
    case 2: {
        return build<char, InfinityBoard, bgf::RandomPlayer<char>>(
            std::make_shared<InfinityBoard>(), 'X', 'O', "Player X", "Player O",
            first, second, InputMode::CELL);
    }
    case 3: {
        auto session = build<int, NumericalBoard, bgf::RandomPlayer<int>>(
            std::make_shared<NumericalBoard>(), 1, 2, "Player 1 (odd)", "Player 2 (even)",
            first, second, InputMode::CHOICE);
        session->set_choices(unused_numbers);
        return session;
    }
    case 4: {
        return build<char, MemoryBoard, bgf::RandomPlayer<char>>(
            std::make_shared<MemoryBoard>('#'), 'X', 'O', "Player X", "Player O",
            first, second, InputMode::CELL);
    }
    case 5: {
        return build<char, FourByFourBoard, FourByFourMinimaxPlayer>(
            std::make_shared<FourByFourBoard>(), 'X', 'O', "Player X", "Player O",
            first, second, InputMode::PIECE);
    }
    case 6: {
        return build<char, XO5Board, XO5MinimaxPlayer>(
            std::make_shared<XO5Board>(), 'X', 'O', "Player X", "Player O",
            first, second, InputMode::CELL);
    }
    case 7: {
        return build<char, FourInRowBoard, bgf::RandomPlayer<char>>(
            std::make_shared<FourInRowBoard>(), 'X', 'O', "Player X", "Player O",
            first, second, InputMode::COLUMN);
    }
    case 8: {
        auto session = build<char, PyramidBoard, bgf::RandomPlayer<char>>(
            std::make_shared<PyramidBoard>(), 'X', 'O', "Player X", "Player O",
            first, second, InputMode::CELL);
        session->set_exists(PyramidBoard::is_cell);
        return session;
    }
    case 9: {
        auto session = build<char, SUSBoard, bgf::RandomPlayer<char>>(
            std::make_shared<SUSBoard>(), 'X', 'O', "Player X", "Player O",
            first, second, InputMode::CHOICE);
        session->set_choices(letters_s_and_u);
        session->set_info(sus_scores);
        return session;
    }
    case 10: {
        auto session = build<char, WordBoard, WordSmartPlayer>(
            std::make_shared<WordBoard>(), '1', '2', "Player 1", "Player 2",
            first, second, InputMode::CHOICE);
        session->set_choices(letters_from_a_to_z);
        return session;
    }
    default:
        return nullptr;
    }
}
