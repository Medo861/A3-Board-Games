#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
using namespace std;

constexpr int ODD_PLAYER = 1;
constexpr int EVEN_PLAYER = 2;

class NumbersBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;

    bool is_used(int number) const;

public:
    NumbersBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    unique_ptr<bgf::Board<int>> clone() const override;
    vector<bgf::Move<int>> get_valid_moves(int player) const override;

    int current_player() const;
    int last_mover() const;
    bool has_fifteen_line() const;
};

class NumbersMinimaxPlayer : public bgf::Player<int> {
private:
    int alphabeta(NumbersBoard& sim, int depth, int alpha, int beta) const;

public:
    NumbersMinimaxPlayer(string name, int player_id);

    optional<bgf::Move<int>> choose_move() override;
};

class NumbersConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumbersConsoleUI();

    void display_board_matrix(const vector<vector<int>>& matrix) const override;
    array<shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
