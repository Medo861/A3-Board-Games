#pragma once

#include "BoardGame_Framework.h"
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    static constexpr int TARGET = 15;
    bool used[10];

    static bool line_sums_to_target(int a, int b, int c);

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};
