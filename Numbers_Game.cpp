#include "Numbers_Game.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <set>
using namespace std;

const int TARGET_SUM = 15;
const int TOTAL_MOVES = 9;

const int LINES[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
    {0, 4, 8}, {2, 4, 6}
};

// ---------- NumbersBoard ----------

NumbersBoard::NumbersBoard() : bgf::Board<int>(3, 3, BLANK) {}

bool NumbersBoard::is_used(int number) const {
    for (const auto& row : board)
        for (int cell : row)
            if (cell == number) return true;
    return false;
}

int NumbersBoard::current_player() const {
    return (n_moves % 2 == 0) ? ODD_PLAYER : EVEN_PLAYER;
}

int NumbersBoard::last_mover() const {
    return (n_moves % 2 == 1) ? ODD_PLAYER : EVEN_PLAYER;
}

bool NumbersBoard::has_fifteen_line() const {
    auto at = [this](int i) { return board[i / 3][i % 3]; };

    for (const auto& line : LINES) {
        int a = at(line[0]);
        int b = at(line[1]);
        int c = at(line[2]);
        if (a != BLANK && b != BLANK && c != BLANK && a + b + c == TARGET_SUM)
            return true;
    }
    return false;
}

bool NumbersBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (number < 1 || number > 9 || is_used(number)) return false;

    int owner = (number % 2 == 1) ? ODD_PLAYER : EVEN_PLAYER;
    if (owner != current_player()) return false;

    board[x][y] = number;
    ++n_moves;
    return true;
}

bool NumbersBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumbersBoard::is_win(const bgf::Player<int>& player) const {
    return player.get_symbol() == last_mover() && has_fifteen_line();
}

bool NumbersBoard::is_draw(const bgf::Player<int>&) const {
    return n_moves == TOTAL_MOVES && !has_fifteen_line();
}

unique_ptr<bgf::Board<int>> NumbersBoard::clone() const {
    return make_unique<NumbersBoard>(*this);
}

vector<bgf::Move<int>> NumbersBoard::get_valid_moves(int player) const {
    vector<bgf::Move<int>> moves;
    if (player != current_player()) return moves;

    int first = (player == ODD_PLAYER) ? 1 : 2;

    for (int number = first; number <= 9; number += 2) {
        if (is_used(number)) continue;
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < columns; ++j)
                if (board[i][j] == BLANK)
                    moves.emplace_back(i, j, number);
    }
    return moves;
}

// ---------- NumbersMinimaxPlayer ----------

NumbersMinimaxPlayer::NumbersMinimaxPlayer(string name, int player_id)
    : bgf::Player<int>(name, player_id, bgf::PlayerType::AI) {}

int NumbersMinimaxPlayer::alphabeta(NumbersBoard& sim, int depth, int alpha, int beta) const {
    if (sim.has_fifteen_line())
        return (sim.last_mover() == symbol) ? 10 - depth : depth - 10;
    if (sim.get_n_moves() == TOTAL_MOVES) return 0;

    int current = sim.current_player();
    bool maximizing = (current == symbol);
    int best = maximizing ? INT_MIN : INT_MAX;

    vector<bgf::Move<int>> moves = sim.get_valid_moves(current);

    for (const auto& move : moves) {
        sim.update_board(move);
        bool wins = sim.has_fifteen_line();
        sim.undo_move(move);
        if (wins) return maximizing ? 9 - depth : depth - 9;
    }

    for (const auto& move : moves) {
        sim.update_board(move);
        int score = alphabeta(sim, depth + 1, alpha, beta);
        sim.undo_move(move);

        if (maximizing) {
            best = max(best, score);
            alpha = max(alpha, best);
        }
        else {
            best = min(best, score);
            beta = min(beta, best);
        }
        if (alpha >= beta) break;
    }
    return best;
}

optional<bgf::Move<int>> NumbersMinimaxPlayer::choose_move() {
    const auto* live = dynamic_cast<const NumbersBoard*>(get_board_ptr());
    if (!live) return nullopt;

    NumbersBoard sim(*live);
    optional<bgf::Move<int>> best_move;
    int best_score = INT_MIN;

    for (const auto& move : sim.get_valid_moves(symbol)) {
        sim.update_board(move);
        int score = alphabeta(sim, 1, best_score, INT_MAX);
        sim.undo_move(move);

        if (!best_move || score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// ---------- NumbersConsoleUI ----------

NumbersConsoleUI::NumbersConsoleUI() : bgf::ConsoleUI<int>(3) {}

void NumbersConsoleUI::display_board_matrix(const vector<vector<int>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = int(matrix.size());
    int cols = int(matrix[0].size());
    string separator = "   " + string(4 * cols + 1, '-');

    cout << "\n    ";
    for (int j = 0; j < cols; ++j)
        cout << ' ' << j << "  ";
    cout << "\n" << separator << "\n";

    for (int i = 0; i < rows; ++i) {
        cout << ' ' << i << " |";
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] == 0) cout << " . |";
            else cout << ' ' << matrix[i][j] << " |";
        }
        cout << "\n" << separator << "\n";
    }
    cout << endl;
}

array<shared_ptr<bgf::Player<int>>, 2> NumbersConsoleUI::setup_players() {
    auto create_player = [this](const string& label, int id) -> shared_ptr<bgf::Player<int>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
            return make_shared<bgf::RandomPlayer<int>>(name, id);
        if (type == bgf::PlayerType::AI)
            return make_shared<NumbersMinimaxPlayer>(name, id);
        return make_shared<bgf::Player<int>>(name, id, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player 1 (odd numbers)", ODD_PLAYER),
        create_player("Player 2 (even numbers)", EVEN_PLAYER)
    };
}

optional<bgf::Move<int>> NumbersConsoleUI::get_human_move(const bgf::Player<int>& player) {
    const bgf::Board<int>* board = player.get_board_ptr();

    vector<bgf::Move<int>> valid;
    if (board) valid = board->get_valid_moves(player.get_symbol());

    set<int> numbers;
    for (const auto& m : valid) numbers.insert(m.get_symbol());

    cout << "\n" << player.get_name() << ", your numbers left: ";
    for (int n : numbers) cout << n << ' ';
    cout << "\nEnter row, column and number (rows/columns 0-2, number 1-9): ";

    while (true) {
        int row, col, number;

        if (!(cin >> row >> col >> number)) {
            if (cin.eof()) {
                cout << "\nInput closed. Exiting.\n";
                exit(0);
            }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Enter three numbers: ";
            continue;
        }

        bool allowed = !board || any_of(valid.begin(), valid.end(), [&](const bgf::Move<int>& m) {
            return m.get_x() == row && m.get_y() == col && m.get_symbol() == number;
        });

        if (allowed) return bgf::Move<int>(row, col, number);

        cout << "Not allowed (cell taken, number already used, or not one of your numbers). Try again: ";
    }
}