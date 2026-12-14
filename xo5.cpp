#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using Move = pair<int, int>;

// ================= Generic Board<T> =================
template <typename T>
class Board {
public:
    Board(int rows, int cols, T empty_value)
        : rows_(rows), cols_(cols), empty_(empty_value),
          grid_(rows, vector<T>(cols, empty_value)) {}
    virtual ~Board() = default;

    int rows() const { return rows_; }
    int cols() const { return cols_; }
    bool in_bounds(int r, int c) const { return r >= 0 && r < rows_ && c >= 0 && c < cols_; }
    T get(int r, int c) const { return grid_[r][c]; }
    void set(int r, int c, T v) { grid_[r][c] = v; }
    bool is_empty_cell(int r, int c) const { return grid_[r][c] == empty_; }

    int empty_count() const {
        int cnt = 0;
        for (const auto& row : grid_)
            for (T v : row)
                if (v == empty_) ++cnt;
        return cnt;
    }

protected:
    int rows_, cols_;
    T empty_;
    vector<vector<T>> grid_;
};

// ================= 5x5 XO Board =================
class XO5Board : public Board<char> {
public:
    static constexpr int N = 5;

    XO5Board() : Board<char>(N, N, '.') {}

    static char other(char p) { return p == 'X' ? 'O' : 'X'; }

    bool is_valid_move(int r, int c) const {
        return in_bounds(r, c) && is_empty_cell(r, c);
    }

    bool make_move(int r, int c, char p) {
        if (!is_valid_move(r, c)) return false;
        set(r, c, p);
        return true;
    }

    vector<Move> get_valid_moves() const {
        vector<Move> moves;
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                if (is_empty_cell(r, c)) moves.push_back({r, c});
        return moves;
    }

    // Game ends when exactly one empty cell is left (24 moves in total).
    bool is_over() const { return empty_count() == 1; }

    // Number of 3-in-a-row lines (sliding windows) owned by p.
    int count_lines(char p) const {
        int cnt = 0;
        for_each_window([&](const Move* cells) {
            bool all = true;
            for (int k = 0; k < 3 && all; ++k)
                all = get(cells[k].first, cells[k].second) == p;
            if (all) ++cnt;
        });
        return cnt;
    }

    // Final result (only meaningful when the game is over).
    bool is_win(char p) const {
        return is_over() && count_lines(p) > count_lines(other(p));
    }

    bool is_draw() const {
        return is_over() && count_lines('X') == count_lines('O');
    }

    // Heuristic for depth-limited search: completed lines + partial potential.
    int evaluate(char me) const {
        char op = other(me);
        int score = 0;
        for_each_window([&](const Move* cells) {
            int m = 0, o = 0;
            for (int k = 0; k < 3; ++k) {
                char v = get(cells[k].first, cells[k].second);
                if (v == me) ++m;
                else if (v == op) ++o;
            }
            if (m == 3)                score += 1000;
            else if (o == 3)           score -= 1000;
            else if (o == 0 && m > 0)  score += m * m * 10;
            else if (m == 0 && o > 0)  score -= o * o * 10;
        });
        return score;
    }

private:
    // Calls f(cells) for every 3-cell window: rows, columns, and both diagonals.
    template <class F>
    void for_each_window(F f) const {
        static const int dr[4] = {0, 1, 1, 1};
        static const int dc[4] = {1, 0, 1, -1};
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                for (int d = 0; d < 4; ++d) {
                    int er = r + 2 * dr[d], ec = c + 2 * dc[d];
                    if (!in_bounds(er, ec)) continue;
                    Move cells[3];
                    for (int k = 0; k < 3; ++k)
                        cells[k] = {r + k * dr[d], c + k * dc[d]};
                    f(cells);
                }
    }
};

// ================= Players =================
class Player {
public:
    Player(char symbol, string name) : sym_(symbol), name_(move(name)) {}
    virtual ~Player() = default;

    virtual Move choose_move(const XO5Board& b) = 0;
    char symbol() const { return sym_; }
    const string& name() const { return name_; }

protected:
    char sym_;
    string name_;
};

class HumanPlayer : public Player {
public:
    using Player::Player;

    Move choose_move(const XO5Board& b) override {
        while (true) {
            cout << name_ << " (" << sym_ << ") - ادخل الصف والعمود (0-4): ";
            int r, c;
            if (!(cin >> r >> c)) exit(0);
            if (b.is_valid_move(r, c)) return {r, c};
            cout << "حركة غير صحيحة، جرب تاني.\n";
        }
    }
};

class RandomPlayer : public Player {
public:
    RandomPlayer(char s, string n = "Random") : Player(s, move(n)) {}

    Move choose_move(const XO5Board& b) override {
        auto moves = b.get_valid_moves();
        size_t idx = uniform_int_distribution<size_t>(0, moves.size() - 1)(rng_);
        return moves[idx];
    }

private:
    mt19937 rng_{random_device{}()};
};

class MinimaxPlayer : public Player {
public:
    MinimaxPlayer(char s, int depth = 4, string n = "AI")
        : Player(s, move(n)), depth_(depth) {}

    Move choose_move(const XO5Board& b) override {
        auto moves = b.get_valid_moves();
        Move best_move = moves.front();
        int best = INT_MIN;
        for (auto m : moves) {
            XO5Board next = b;
            next.make_move(m.first, m.second, sym_);
            int v = minimax(next, depth_ - 1, INT_MIN, INT_MAX, false);
            if (v > best) {
                best = v;
                best_move = m;
            }
        }
        return best_move;
    }

private:
    int depth_;

    int terminal_score(const XO5Board& b) const {
        // Exact result at game end, scaled so it dominates heuristic scores.
        int diff = b.count_lines(sym_) - b.count_lines(XO5Board::other(sym_));
        return diff * 1000000;
    }

    int minimax(const XO5Board& b, int depth, int alpha, int beta, bool maximizing) {
        if (b.is_over()) return terminal_score(b);
        if (depth == 0) return b.evaluate(sym_);

        char current = maximizing ? sym_ : XO5Board::other(sym_);
        auto moves = b.get_valid_moves();

        if (maximizing) {
            int v = INT_MIN;
            for (auto m : moves) {
                XO5Board next = b;
                next.make_move(m.first, m.second, current);
                v = max(v, minimax(next, depth - 1, alpha, beta, false));
                alpha = max(alpha, v);
                if (beta <= alpha) break;
            }
            return v;
        } else {
            int v = INT_MAX;
            for (auto m : moves) {
                XO5Board next = b;
                next.make_move(m.first, m.second, current);
                v = min(v, minimax(next, depth - 1, alpha, beta, true));
                beta = min(beta, v);
                if (beta <= alpha) break;
            }
            return v;
        }
    }
};

// ================= Game =================
void print_board(const XO5Board& b) {
    cout << "    0 1 2 3 4\n";
    for (int r = 0; r < b.rows(); ++r) {
        cout << "  " << r << " ";
        for (int c = 0; c < b.cols(); ++c)
            cout << b.get(r, c) << ' ';
        cout << '\n';
    }
    cout << '\n';
}

void play_game(Player& x, Player& o) {
    XO5Board board;
    int turn = 0; // X starts

    while (!board.is_over()) {
        Player& p = (turn == 0) ? x : o;
        print_board(board);
        Move m = p.choose_move(board);
        board.make_move(m.first, m.second, p.symbol());
        turn ^= 1;
    }

    print_board(board);
    int lx = board.count_lines('X');
    int lo = board.count_lines('O');
    cout << "X lines: " << lx << "\n";
    cout << "O lines: " << lo << "\n";

    if (board.is_draw())
        cout << "النتيجة: تعادل!\n";
    else if (board.is_win('X'))
        cout << "الفايز: X (" << x.name() << ")\n";
    else
        cout << "الفايز: O (" << o.name() << ")\n";
}

int main() {
    cout << "1) Human (X) vs AI (O)\n";
    cout << "2) Random (X) vs AI (O)\n";
    cout << "اختار: ";
    int mode;
    cin >> mode;

    if (mode == 2) {
        RandomPlayer x('X');
        MinimaxPlayer o('O', 4, "AI");
        play_game(x, o);
    } else {
        HumanPlayer x('X', "You");
        MinimaxPlayer o('O', 4, "AI");
        play_game(x, o);
    }
    return 0;
}
