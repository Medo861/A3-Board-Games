#include "XO5_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>

namespace {

using Matrix = std::vector<std::vector<char>>;

char opponent(char s) {
    return (s == 'X') ? 'O' : 'X';
}

// Calls f(window) for every run of 3 cells in rows, columns and both diagonals.
// Every starting cell is checked, so overlapping runs are all visited.
template <class F>
void for_each_window(const Matrix& m, F f) {
    const int rows = static_cast<int>(m.size());
    const int cols = rows > 0 ? static_cast<int>(m[0].size()) : 0;
    static const int dr[4] = { 0, 1, 1, 1 };
    static const int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            for (int d = 0; d < 4; ++d) {
                int er = r + 2 * dr[d];
                int ec = c + 2 * dc[d];
                if (er < 0 || er >= rows || ec < 0 || ec >= cols) continue;

                char window[3];
                for (int k = 0; k < 3; ++k)
                    window[k] = m[r + k * dr[d]][c + k * dc[d]];
                f(window);
            }
        }
    }
}

// Number of 3-in-a-row lines owned by symbol s.
int count_lines_in(const Matrix& m, char s) {
    int count = 0;
    for_each_window(m, [&](const char w[3]) {
        if (w[0] == s && w[1] == s && w[2] == s) ++count;
    });
    return count;
}

// Heuristic score from the point of view of `me`, used at the search depth limit.
int heuristic(const Matrix& m, char me) {
    const char op = opponent(me);
    int score = 0;
    for_each_window(m, [&](const char w[3]) {
        int mine = 0, theirs = 0;
        for (int k = 0; k < 3; ++k) {
            if (w[k] == me) ++mine;
            else if (w[k] == op) ++theirs;
        }

        if (mine == 3)                  score += 1000;
        else if (theirs == 3)           score -= 1000;
        else if (theirs == 0 && mine > 0)  score += mine * mine * 10;
        else if (mine == 0 && theirs > 0)  score -= theirs * theirs * 10;
    });
    return score;
}

} // namespace

// ==================== XO5Board ====================

XO5Board::XO5Board()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
}

bool XO5Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (is_over() || !in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool XO5Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool XO5Board::is_over() const {
    return n_moves >= TOTAL_MOVES;
}

int XO5Board::count_lines(char symbol) const {
    return count_lines_in(board, symbol);
}

// Results are decided only once the game is over (all cells but one are filled).
bool XO5Board::is_win(const bgf::Player<char>& player) const {
    if (!is_over()) return false;
    char s = player.get_symbol();
    return count_lines(s) > count_lines(opponent(s));
}

bool XO5Board::is_lose(const bgf::Player<char>& player) const {
    if (!is_over()) return false;
    char s = player.get_symbol();
    return count_lines(s) < count_lines(opponent(s));
}

bool XO5Board::is_draw(const bgf::Player<char>& player) const {
    if (!is_over()) return false;
    char s = player.get_symbol();
    return count_lines(s) == count_lines(opponent(s));
}

std::unique_ptr<bgf::Board<char>> XO5Board::clone() const {
    return std::make_unique<XO5Board>(*this);
}

std::vector<bgf::Move<char>> XO5Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (is_over()) return moves;

    moves.reserve(SIZE * SIZE - n_moves);
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== XO5MinimaxPlayer ====================

XO5MinimaxPlayer::XO5MinimaxPlayer(std::string name, char symbol, int depth)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
      depth_(depth) {
}

int XO5MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,
    int alpha, int beta, bool is_maximizing) const {
    const char me = this->symbol;
    const char op = opponent(me);
    const Matrix& m = sim_board.get_board_matrix();

    // Game over: exact result, scaled so it outweighs any heuristic score.
    if (sim_board.get_n_moves() >= XO5Board::TOTAL_MOVES) {
        return (count_lines_in(m, me) - count_lines_in(m, op)) * 1000000;
    }

    // Depth limit reached: use the heuristic.
    if (depth == 0) {
        return heuristic(m, me);
    }

    const char turn = is_maximizing ? me : op;
    auto moves = sim_board.get_valid_moves(turn);
    if (moves.empty()) return heuristic(m, me);

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best = std::max(best, minimax(sim_board, depth - 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }

    int best = std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        sim_board.update_board(move);
        best = std::min(best, minimax(sim_board, depth - 1, alpha, beta, true));
        sim_board.undo_move(move);

        beta = std::min(beta, best);
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> XO5MinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, depth_ - 1,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
            false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== XO5ConsoleUI ====================

XO5ConsoleUI::XO5ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO5ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<XO5MinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> XO5ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const int max_index = XO5Board::SIZE - 1;
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to " << max_index << "): ";

    while (!(std::cin >> x >> y) || x < 0 || x > max_index || y < 0 || y > max_index) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and "
            << max_index << ": ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
