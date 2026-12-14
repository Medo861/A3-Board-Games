#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class XO5Board : public bgf::Board<char> {
public:
    static constexpr int SIZE = 5;
    static constexpr char BLANK = '.';
    static constexpr int TOTAL_MOVES = SIZE * SIZE - 1;

    XO5Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool is_over() const;
    int count_lines(char symbol) const;
};

class XO5MinimaxPlayer : public bgf::Player<char> {
public:
    XO5MinimaxPlayer(std::string name, char symbol, int depth = 4);

    std::optional<bgf::Move<char>> choose_move() override;

private:
    int depth_;

    int minimax(bgf::Board<char>& sim_board, int depth,
        int alpha, int beta, bool is_maximizing) const;
};

class XO5ConsoleUI : public bgf::ConsoleUI<char> {
public:
    XO5ConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
