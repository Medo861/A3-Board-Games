#include "NumericalBoard.h"

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
    for (int i = 0; i < 10; ++i) used[i] = false;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (num < 1 || num > 9 || used[num]) return false;

    bool odd_turn = (n_moves % 2 == 0);
    if ((num % 2 == 1) != odd_turn) return false;

    board[x][y] = num;
    used[num] = true;
    ++n_moves;
    return true;
}

bool NumericalBoard::line_sums_to_target(int a, int b, int c) {
    return a != BLANK && b != BLANK && c != BLANK && (a + b + c == TARGET);
}

bool NumericalBoard::is_win(const bgf::Player<int>&) const {
    for (int i = 0; i < 3; ++i) {
        if (line_sums_to_target(board[i][0], board[i][1], board[i][2])) return true;
        if (line_sums_to_target(board[0][i], board[1][i], board[2][i])) return true;
    }
    return line_sums_to_target(board[0][0], board[1][1], board[2][2]) ||
           line_sums_to_target(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    bool odd = (symbol % 2 == 1);

    for (int num = odd ? 1 : 2; num <= 9; num += 2) {
        if (used[num]) continue;
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < columns; ++j)
                if (board[i][j] == BLANK)
                    moves.emplace_back(i, j, num);
    }
    return moves;
}