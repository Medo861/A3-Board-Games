// 4x4 Tic-Tac-Toe (movement variant)
// Build: g++ -std=c++17 -O2 -Wall -Wextra -o ttt4x4 ttt4x4.cpp
//
// Rules chosen (documented in the report):
//  - Starting layout: row 0 = O X O X, row 3 = X O X O, rows 1-2 empty.
//  - X moves first.
//  - Each turn: move one of your pieces to an adjacent empty cell
//    (up, down, left, right). No diagonal moves, no jumping.
//  - Win: after your move, if you have 3 in a row, column or diagonal you win.
//    Only the player who just moved is checked.
//  - No legal move: the turn passes. If neither side can move, it's a draw.
//  - Endless play: the game is a draw once MAX_PLIES total moves are made.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <vector>

constexpr int N = 4;            // board size (N x N)
constexpr int WIN_LEN = 3;      // cells needed in a line to win
constexpr char EMPTY = '.';
constexpr char X = 'X';
constexpr char O = 'O';
constexpr int MAX_PLIES = 100;  // total moves (both sides) before a draw
constexpr int AI_DEPTH = 5;     // minimax search depth in plies
constexpr int WIN_SCORE = 1000000;
constexpr int INF = 1000000000;

char opponent(char s) { return s == X ? O : X; }

struct Pos {
    int r = 0;
    int c = 0;
    bool in_bounds() const { return r >= 0 && r < N && c >= 0 && c < N; }
};

// A move slides one of your pieces to an adjacent empty cell.
// The origin is the cell it left, so update_board() can free it.
template <typename T>
class Move {
public:
    Move(T symbol, Pos destination, std::optional<Pos> origin = std::nullopt)
        : symbol_(symbol), dest_(destination), origin_(origin) {}

    T symbol() const { return symbol_; }
    Pos get_destination() const { return dest_; }
    bool has_origin() const { return origin_.has_value(); }
    Pos get_origin() const { return *origin_; }  // check has_origin() first

private:
    T symbol_;
    Pos dest_;
    std::optional<Pos> origin_;
};

using Window = std::array<Pos, WIN_LEN>;

// All 3-cell lines on the board: rows, columns and both diagonals.
// For 4x4 that is 8 + 8 + 4 + 4 = 24 windows.
const std::vector<Window>& windows() {
    static const std::vector<Window> all = [] {
        const int dr[] = {0, 1, 1, 1};
        const int dc[] = {1, 0, 1, -1};
        std::vector<Window> out;
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                for (int d = 0; d < 4; ++d) {
                    Window w{};
                    bool ok = true;
                    for (int i = 0; i < WIN_LEN && ok; ++i) {
                        w[i] = Pos{r + dr[d] * i, c + dc[d] * i};
                        ok = w[i].in_bounds();
                    }
                    if (ok) out.push_back(w);
                }
        return out;
    }();
    return all;
}

class Board {
public:
    Board() {
        for (auto& row : grid_) row.fill(EMPTY);
        grid_[0] = {O, X, O, X};  // starting layout
        grid_[3] = {X, O, X, O};
    }

    char at(Pos p) const { return grid_[p.r][p.c]; }

    std::vector<Pos> positions_of(char s) const {
        std::vector<Pos> out;
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                if (grid_[r][c] == s) out.push_back(Pos{r, c});
        return out;
    }

    // Empties the origin cell and fills the destination cell.
    void update_board(const Move<char>& m) {
        if (m.has_origin()) set(m.get_origin(), EMPTY);
        set(m.get_destination(), m.symbol());
    }

    // Reverts update_board(). Used by minimax instead of copying the board.
    void undo_move(const Move<char>& m) {
        set(m.get_destination(), EMPTY);
        if (m.has_origin()) set(m.get_origin(), m.symbol());
    }

    Board clone() const { return *this; }

    // Every legal move for s: each of its pieces to each adjacent empty cell.
    std::vector<Move<char>> get_valid_moves(char s) const {
        static const int dr[] = {-1, 1, 0, 0};
        static const int dc[] = {0, 0, -1, 1};
        std::vector<Move<char>> moves;
        for (Pos p : positions_of(s))
            for (int k = 0; k < 4; ++k) {
                Pos q{p.r + dr[k], p.c + dc[k]};
                if (q.in_bounds() && at(q) == EMPTY) moves.emplace_back(s, q, p);
            }
        return moves;
    }

    bool is_win(char s) const {
        for (const auto& w : windows()) {
            if (std::all_of(w.begin(), w.end(), [&](Pos p) { return at(p) == s; }))
                return true;
        }
        return false;
    }

    // Heuristic for the search: lines that only `me` can still complete
    // count for me, lines that only `opp` can complete count against me.
    int evaluate(char me, char opp) const {
        static const int weight[WIN_LEN + 1] = {0, 1, 10, 100};
        int score = 0;
        for (const auto& w : windows()) {
            int mine = 0, theirs = 0;
            for (Pos p : w) {
                if (at(p) == me) ++mine;
                else if (at(p) == opp) ++theirs;
            }
            if (theirs == 0) score += weight[mine];
            else if (mine == 0) score -= weight[theirs];
        }
        return score;
    }

    void print() const {
        std::cout << "\n    ";
        for (int c = 0; c < N; ++c) std::cout << ' ' << c << ' ';
        std::cout << '\n';
        for (int r = 0; r < N; ++r) {
            std::cout << ' ' << r << "  ";
            for (int c = 0; c < N; ++c) std::cout << ' ' << grid_[r][c] << ' ';
            std::cout << '\n';
        }
        std::cout << '\n';
    }

private:
    void set(Pos p, char s) { grid_[p.r][p.c] = s; }

    std::array<std::array<char, N>, N> grid_{};
};

// Scores the position from `me`'s point of view. `turn` is the side to move.
int minimax(Board& b, char me, char turn, int depth, int plies, int alpha, int beta) {
    const char other = opponent(turn);
    if (b.is_win(me)) return WIN_SCORE + depth;   // sooner wins score higher
    if (b.is_win(other)) return -WIN_SCORE - depth;
    if (plies >= MAX_PLIES) return 0;
    if (depth == 0) return b.evaluate(me, opponent(me));

    auto moves = b.get_valid_moves(turn);
    if (moves.empty()) {
        // No legal move: pass. If the other side is stuck too, it's a draw.
        if (b.get_valid_moves(other).empty()) return 0;
        return minimax(b, me, other, depth - 1, plies, alpha, beta);
    }

    const bool maximizing = (turn == me);
    int best = maximizing ? -INF : INF;
    for (const auto& m : moves) {
        b.update_board(m);
        const int val = minimax(b, me, other, depth - 1, plies + 1, alpha, beta);
        b.undo_move(m);
        if (maximizing) {
            best = std::max(best, val);
            alpha = std::max(alpha, best);
        } else {
            best = std::min(best, val);
            beta = std::min(beta, best);
        }
        if (alpha >= beta) break;
    }
    return best;
}

std::optional<Move<char>> best_move(Board& b, char me, int plies) {
    auto moves = b.get_valid_moves(me);
    if (moves.empty()) return std::nullopt;

    Move<char> best = moves.front();
    int best_val = -INF;
    for (const auto& m : moves) {
        b.update_board(m);
        const int val = minimax(b, me, opponent(me), AI_DEPTH - 1, plies + 1, -INF, INF);
        b.undo_move(m);
        if (val > best_val) {
            best_val = val;
            best = m;
        }
    }
    return best;
}

int read_int(int lo, int hi) {
    while (true) {
        int v;
        if (!(std::cin >> v)) {
            std::cout << "\nInput closed. Bye.\n";
            std::exit(0);
        }
        if (v >= lo && v <= hi) return v;
        std::cout << "Enter a number from " << lo << " to " << hi << ": ";
    }
}

void print_move(const Move<char>& m) {
    const Pos o = m.get_origin();
    const Pos d = m.get_destination();
    std::cout << m.symbol() << " (" << o.r << "," << o.c << ") -> (" << d.r << "," << d.c << ")";
}

int main() {
    Board board;
    std::cout << "4x4 Tic-Tac-Toe (movement variant)\n";
    std::cout << "1) Two players    2) You (X) vs computer (O)\n> ";
    const bool vs_ai = read_int(1, 2) == 2;

    char turn = X;
    int plies = 0;

    while (true) {
        board.print();
        std::cout << turn << " to move (" << plies << "/" << MAX_PLIES << " moves played)\n";

        auto moves = board.get_valid_moves(turn);
        if (moves.empty()) {
            std::cout << turn << " has no legal move. Turn passes.\n";
            if (board.get_valid_moves(opponent(turn)).empty()) {
                board.print();
                std::cout << "Neither side can move. It's a draw.\n";
                return 0;
            }
            turn = opponent(turn);
            continue;
        }

        Move<char> chosen = moves.front();
        if (vs_ai && turn == O) {
            chosen = *best_move(board, O, plies);
            std::cout << "Computer: ";
            print_move(chosen);
            std::cout << '\n';
        } else {
            std::cout << "Your moves:\n";
            for (std::size_t i = 0; i < moves.size(); ++i) {
                std::cout << "  [" << i << "] ";
                print_move(moves[i]);
                std::cout << '\n';
            }
            std::cout << "Pick a move number: ";
            chosen = moves[read_int(0, static_cast<int>(moves.size()) - 1)];
        }

        board.update_board(chosen);
        ++plies;

        // Only the player who just moved can win on this move.
        if (board.is_win(turn)) {
            board.print();
            std::cout << turn << " wins!\n";
            return 0;
        }
        if (plies >= MAX_PLIES) {
            board.print();
            std::cout << "Move limit reached. It's a draw.\n";
            return 0;
        }
        turn = opponent(turn);
    }
}
