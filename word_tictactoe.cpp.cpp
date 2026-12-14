#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

// The 8 lines of a 3x3 board, each read left->right or top->bottom.
const std::array<std::array<std::pair<int, int>, 3>, 8> LINES = {{
    {{{0,0}, {0,1}, {0,2}}},   // row 1
    {{{1,0}, {1,1}, {1,2}}},   // row 2
    {{{2,0}, {2,1}, {2,2}}},   // row 3
    {{{0,0}, {1,0}, {2,0}}},   // column 1
    {{{0,1}, {1,1}, {2,1}}},   // column 2
    {{{0,2}, {1,2}, {2,2}}},   // column 3
    {{{0,0}, {1,1}, {2,2}}},   // main diagonal: top-left -> bottom-right
    {{{0,2}, {1,1}, {2,0}}},   // anti diagonal: top-right -> bottom-left
}};

// Reads dic.txt (one word per line) and keeps only 3-letter words in upper case.
std::shared_ptr<const std::unordered_set<std::string>> load_dictionary(const std::string& path) {
    std::ifstream in(path);
    if (!in)
        throw std::runtime_error("Cannot open dictionary file: " + path);

    auto words = std::make_shared<std::unordered_set<std::string>>();
    std::string word;
    while (in >> word) {
        if (word.size() != 3)
            continue;
        for (char& ch : word)
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        words->insert(word);
    }
    return words;
}

// True if the given player (the opponent in practice) has a move that wins right now.
bool has_winning_move(const bgf::Board<char>& board, const bgf::Player<char>& who) {
    for (const auto& move : board.get_valid_moves('?')) {
        std::unique_ptr<bgf::Board<char>> sim = board.clone();
        if (sim && sim->update_board(move) && sim->is_win(who))
            return true;
    }
    return false;
}

} // namespace

// ==================== WordBoard ====================

WordBoard::WordBoard(const std::string& dict_path)
    : bgf::Board<char>(3, 3, BLANK), dictionary(load_dictionary(dict_path)) {
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;
    if (!std::isalpha(static_cast<unsigned char>(letter)))
        return false;

    board[x][y] = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    ++n_moves;
    last_x = x;
    last_y = y;
    return true;
}

// Only lines through the last move are checked, so a win is counted
// only when the word was formed by the current move.
bool WordBoard::is_win(const bgf::Player<char>& /*player*/) const {
    if (last_x < 0)
        return false;
    return !find_word_through(last_x, last_y).empty();
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char /*symbol*/) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != BLANK)
                continue;
            for (char c = 'A'; c <= 'Z'; ++c)
                moves.emplace_back(i, j, c);
        }
    }
    return moves;
}

std::string WordBoard::find_word_through(int x, int y) const {
    for (const auto& line : LINES) {
        bool passes_through = false;
        std::string word;
        for (const auto& [r, c] : line) {
            if (r == x && c == y)
                passes_through = true;
            word += board[r][c];
        }
        if (passes_through && dictionary->count(word) > 0)
            return word;
    }
    return "";
}

// ==================== WordSmartPlayer ====================

WordSmartPlayer::WordSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> WordSmartPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board)
        return std::nullopt;

    std::vector<bgf::Move<char>> candidates = board->get_valid_moves(symbol);
    if (candidates.empty())
        return std::nullopt;

    std::shuffle(candidates.begin(), candidates.end(), rng);

    std::optional<bgf::Move<char>> safe_move;
    for (const auto& move : candidates) {
        std::unique_ptr<bgf::Board<char>> sim = board->clone();
        if (!sim || !sim->update_board(move))
            continue;

        if (sim->is_win(*this))
            return move;                                  // completes a word now

        if (!safe_move && !has_winning_move(*sim, *this))
            safe_move = move;                             // opponent can't win next turn
    }

    if (safe_move)
        return safe_move;
    return candidates.front();
}

// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char id) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, id);
        case bgf::PlayerType::AI:
            return std::make_shared<WordSmartPlayer>(name, id);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, id, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    std::cout << "\n" << player.get_name()
        << ", enter row (0-2), column (0-2) and a letter A-Z (example: 1 1 A)\n> ";

    // Skip the newline left over by the previous prompt.
    std::cin >> std::ws;

    std::string line;
    while (true) {
        if (!std::getline(std::cin, line))
            std::exit(0); // input closed

        std::istringstream iss(line);
        int x = -1, y = -1;
        char letter = ' ';
        if ((iss >> x >> y >> letter) &&
            x >= 0 && x < 3 && y >= 0 && y < 3 &&
            std::isalpha(static_cast<unsigned char>(letter))) {
            return bgf::Move<char>(x, y, letter);
        }

        std::cout << "Invalid input. Example: 1 1 A\n> ";
    }
}
