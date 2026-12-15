#pragma once
#include "BoardGame_Framework.h"
#include <vector>
using namespace std;

class PyramidBoard : public bgf::Board<char> {
public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& m) override;
    bool is_win(const bgf::Player<char>& p) const override;
    bool is_draw(const bgf::Player<char>& p) const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    vector<vector<char>> get_display_matrix() const override;

    static bool is_cell(int r, int c);

private:
    bool has_line(char symbol) const;

    char cells[3][5];
    int moves = 0;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const vector<vector<char>>& m) const override;
};