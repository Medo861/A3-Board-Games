#pragma once
#include "BoardGame_Framework.h"
#include <vector>
using namespace std;

class SUSBoard : public bgf::Board<char> {
public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& m) override;
    bool is_win(const bgf::Player<char>& p) const override;
    bool is_lose(const bgf::Player<char>& p) const override;
    bool is_draw(const bgf::Player<char>& p) const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    vector<vector<char>> get_display_matrix() const override;

    int get_score(int player) const { return scores[player]; }

private:
    int count_sus(int r, int c) const;
    bool is_full() const { return moves == 9; }
    int player_index(const bgf::Player<char>& p) const { return p.get_symbol() == 'X' ? 0 : 1; }

    char cells[3][3];
    int scores[2] = {0, 0};
    int moves = 0;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const vector<vector<char>>& m) const override;
};