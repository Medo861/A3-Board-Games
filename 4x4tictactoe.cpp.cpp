#include "FourByFour_Game.h"
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <utility>

namespace {
    constexpr int BOARD_SIZE = 4;
    constexpr int AI_DEPTH = 5;          // search depth in plies
    constexpr int WIN_SCORE = 1000000;
    constexpr int INF = 1000000000;

    using Cell = std::pair<int, int>;
    using Line = std::array<Cell, 3>;

    char opponent_of(char s) { return s == 'X' ? 'O' : 'X'; }

    // All 3-cell lines on the 4x4 board: 8 rows + 8 columns + 4 + 4 diagonals = 24.
    const std::vector<Line>& all_lines() {
        static const std::vector<Line> lines = [] {
            const int dr[] = {0, 1, 1, 1};
            const int dc[] = {1, 0, 1, -1};
            std::vector<Line> out;
            for (int r = 0; r < BOARD_SIZE; ++r)
                for (int c = 0; c < BOARD_SIZE; ++c)
                    for (int d = 0; d < 4; ++d) {
                        Line ln{};
                        bool ok = true;
                        for (int k = 0; k < 3 && ok; ++k) {
                            const int x = r + dr[d] * k;
                            const int y = c + dc[d] * k;
                            ok = x >= 0 && x < BOARD_SIZE && y >= 0 && y < BOARD_SIZE;
                            if (ok) ln[k] = Cell{x, y};
                        }
                        if (ok) out.push_back(ln);
                    }
            return out;
        }();
        return lines;
    }

    // Alpha-beta search. `turn` is the side to move in `sim`.
    // Returns the score from `me`'s point of view.
    int minimax(FourByFourBoard& sim, char me, char turn, int depth, int alpha, int beta) {
        if (sim.has_line(me)) return WIN_SCORE + depth;          // faster wins score higher
        if (sim.has_line(opponent_of(me))) return -WIN_SCORE - depth;
        if (sim.get_n_moves() >= FourByFourBoard::MAX_PLIES) return 0;
        if (depth == 0) return sim.evaluate(me);

        const auto moves = sim.get_valid_moves(turn);
        if (moves.empty()) return 0;   // no legal move -> draw, same as the engine

        const bool maximizing = (turn == me);
        const char next = opponent_of(turn);
        int best = maximizing ? -INF : INF;

        for (const auto& m : moves) {
            sim.update_board(m);
            const int val = minimax(sim, me, next, depth - 1, alpha, beta);
            sim.undo_move(m);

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
}

// ==================== FourByFourBoard ====================

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(BOARD_SIZE, BOARD_SIZE, BLANK) {
    board[0] = {'O', 'X', 'O', 'X'};
    board[3] = {'X', 'O', 'X', 'O'};
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;   // piece-moving game: origin is required

    const int x = move.get_x();
    const int y = move.get_y();
    const char sym = move.get_symbol();
    const auto origin = *move.get_origin();
    const int fx = origin.first;
    const int fy = origin.second;

    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (board[fx][fy] != sym || board[x][y] != BLANK) return false;  // own piece -> empty cell
    if (std::abs(x - fx) + std::abs(y - fy) != 1) return false;      // one orthogonal step

    board[fx][fy] = BLANK;
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    const int x = move.get_x();
    const int y = move.get_y();
    const char sym = move.get_symbol();
    const auto origin = *move.get_origin();
    const int fx = origin.first;
    const int fy = origin.second;

    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (board[x][y] != sym || board[fx][fy] != BLANK) return false;

    board[x][y] = BLANK;
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

bool FourByFourBoard::has_line(char symbol) const {
    for (const auto& line : all_lines()) {
        const bool all_match = std::all_of(line.begin(), line.end(),
            [&](const Cell& c) { return board[c.first][c.second] == symbol; });
        if (all_match) return true;
    }
    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves >= MAX_PLIES) return true;
    // The framework has no "pass": if the next player cannot move, the game is a draw.
    return get_valid_moves(opponent_of(player.get_symbol())).empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    static constexpr int dr[] = {-1, 1, 0, 0};
    static constexpr int dc[] = {0, 0, -1, 1};

    std::vector<bgf::Move<char>> moves;
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < columns; ++y) {
            if (board[x][y] != symbol) continue;
            for (int k = 0; k < 4; ++k) {
                const int nx = x + dr[k];
                const int ny = y + dc[k];
                if (in_bounds(nx, ny) && board[nx][ny] == BLANK)
                    moves.emplace_back(nx, ny, symbol, x, y);   // to (nx,ny), from (x,y)
            }
        }
    }
    return moves;
}

int FourByFourBoard::evaluate(char me) const {
    // Index = how many of my pieces are in a line that has no opponent piece.
    static constexpr int weight[4] = {0, 1, 10, 100};
    const char opp = opponent_of(me);

    int score = 0;
    for (const auto& line : all_lines()) {
        int mine = 0;
        int theirs = 0;
        for (const Cell& c : line) {
            const char v = board[c.first][c.second];
            if (v == me) ++mine;
            else if (v == opp) ++theirs;
        }
        if (theirs == 0) score += weight[mine];
        else if (mine == 0) score -= weight[theirs];
    }
    return score;
}

// ==================== FourByFourMinimaxPlayer ====================

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const auto* live = dynamic_cast<const FourByFourBoard*>(get_board_ptr());
    if (!live) return std::nullopt;

    FourByFourBoard sim(*live);   // search on a copy; the real board is untouched
    const auto candidates = sim.get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    std::optional<bgf::Move<char>> best;
    int best_score = -INF;
    for (const auto& m : candidates) {
        sim.update_board(m);
        const int score = minimax(sim, symbol, opponent_of(symbol), AI_DEPTH - 1, -INF, INF);
        sim.undo_move(m);

        if (!best || score > best_score) {
            best = m;
            best_score = score;
        }
    }
    return best;
}

// ==================== FourByFourConsoleUI ====================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const auto* board = dynamic_cast<const FourByFourBoard*>(player.get_board_ptr());
    if (!board) return std::nullopt;

    const auto moves = board->get_valid_moves(player.get_symbol());
    if (moves.empty()) return std::nullopt;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ") legal moves:\n";
    for (std::size_t i = 0; i < moves.size(); ++i) {
        const auto from = *moves[i].get_origin();
        std::cout << "  [" << i << "] (" << from.first << "," << from.second << ") -> ("
                  << moves[i].get_x() << "," << moves[i].get_y() << ")\n";
    }

    const int last = static_cast<int>(moves.size()) - 1;
    std::cout << "Enter move number (0 to " << last << "): ";

    int choice = -1;
    while (!(std::cin >> choice) || choice < 0 || choice > last) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid. Enter a number from 0 to " << last << ": ";
    }
    return moves[choice];
}
