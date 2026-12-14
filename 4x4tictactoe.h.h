#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// 4x4 Tic-Tac-Toe (movement variant) on the BoardGame framework.
//
// Rules used by this implementation:
//  - Start: row 0 = O X O X, row 3 = X O X O, rows 1 and 2 empty. X moves first.
//  - Each turn a player slides one of its pieces to an adjacent empty cell
//    (up, down, left or right). No diagonal moves, no jumping.
//  - A player wins by getting 3 of its pieces in a row, column or diagonal.
//    Only the player who just moved is checked.
//  - If the next player has no legal move, the game is a draw.
//  - The game is a draw after MAX_PLIES total moves.

class FourByFourBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = '.';
    static constexpr int MAX_PLIES = 100;

    FourByFourBoard();

    // Core rules required by the framework
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // Used by the framework's random player and by the AI
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // Helpers used by the AI
    bool has_line(char symbol) const;  // 3 in a row, column or diagonal
    int evaluate(char me) const;       // heuristic score from `me`'s point of view
};

class FourByFourMinimaxPlayer : public bgf::Player<char> {
public:
    FourByFourMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
