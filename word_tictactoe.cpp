#include <array>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

constexpr char EMPTY_CELL = '.';

enum class MoveResult { Ok, OutOfRange, CellTaken, InvalidLetter };
enum class GameStatus { Playing, Won, Draw };

struct Position {
    int row;
    int col;
};

// ---------- Dictionary ----------
class Dictionary {
public:
    explicit Dictionary(const std::string& path) {
        std::ifstream in(path);
        if (!in)
            throw std::runtime_error("Cannot open dictionary file: " + path);

        std::string word;
        while (in >> word) {
            if (word.size() != 3)
                continue;
            for (char& ch : word)
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            words_.insert(word);
        }
    }

    bool contains(const std::string& word) const { return words_.count(word) > 0; }
    std::size_t size() const { return words_.size(); }

private:
    std::unordered_set<std::string> words_;
};

// ---------- Board ----------
class Board {
public:
    static constexpr int SIZE = 3;

    Board() { cells_.fill(EMPTY_CELL); }

    char get(Position p) const { return cells_[index(p)]; }
    void set(Position p, char ch) { cells_[index(p)] = ch; }
    bool is_empty(Position p) const { return get(p) == EMPTY_CELL; }

    bool is_full() const {
        for (char c : cells_)
            if (c == EMPTY_CELL)
                return false;
        return true;
    }

private:
    static int index(Position p) { return p.row * SIZE + p.col; }
    std::array<char, SIZE * SIZE> cells_{};
};

// ---------- The 8 lines (reading direction: left->right, top->bottom) ----------
using Line = std::array<Position, 3>;

const std::array<Line, 8>& all_lines() {
    static const std::array<Line, 8> lines = {{
        {{{0,0}, {0,1}, {0,2}}},   // row 1
        {{{1,0}, {1,1}, {1,2}}},   // row 2
        {{{2,0}, {2,1}, {2,2}}},   // row 3
        {{{0,0}, {1,0}, {2,0}}},   // column 1
        {{{0,1}, {1,1}, {2,1}}},   // column 2
        {{{0,2}, {1,2}, {2,2}}},   // column 3
        {{{0,0}, {1,1}, {2,2}}},   // main diagonal: top-left -> bottom-right
        {{{0,2}, {1,1}, {2,0}}},   // anti diagonal: top-right -> bottom-left
    }};
    return lines;
}

// ---------- GameEngine (no console code here) ----------
class GameEngine {
public:
    explicit GameEngine(const Dictionary& dict) : dict_(dict) {}

    MoveResult play(Position p, char letter) {
        if (p.row < 0 || p.row >= Board::SIZE || p.col < 0 || p.col >= Board::SIZE)
            return MoveResult::OutOfRange;
        if (!board_.is_empty(p))
            return MoveResult::CellTaken;
        if (!std::isalpha(static_cast<unsigned char>(letter)))
            return MoveResult::InvalidLetter;

        letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        board_.set(p, letter);

        // Only lines passing through the new cell are checked, so the win
        // is counted only if the word was formed by the current move.
        std::string word = find_word_through(p);
        if (!word.empty()) {
            status_ = GameStatus::Won;
            winner_ = current_;
            winning_word_ = word;
        } else if (board_.is_full()) {
            status_ = GameStatus::Draw;
        } else {
            current_ = (current_ == 1) ? 2 : 1;
        }
        return MoveResult::Ok;
    }

    GameStatus status() const { return status_; }
    int current_player() const { return current_; }
    int winner() const { return winner_; }
    const std::string& winning_word() const { return winning_word_; }
    const Board& board() const { return board_; }

private:
    std::string find_word_through(Position p) const {
        for (const Line& line : all_lines()) {
            bool passes_p = false;
            std::string word;
            for (Position q : line) {
                if (q.row == p.row && q.col == p.col)
                    passes_p = true;
                word += board_.get(q);
            }
            if (passes_p && dict_.contains(word))
                return word;
        }
        return "";
    }

    const Dictionary& dict_;
    Board board_;
    int current_ = 1;
    int winner_ = 0;
    GameStatus status_ = GameStatus::Playing;
    std::string winning_word_;
};

// ---------- ConsoleUI ----------
class ConsoleUI {
public:
    void run(GameEngine& engine) {
        while (engine.status() == GameStatus::Playing) {
            print_board(engine.board());
            std::cout << "Player " << engine.current_player()
                      << " - enter: row col letter (example: 2 3 A)\n> ";

            int row, col;
            char letter;
            if (!(std::cin >> row >> col >> letter)) {
                if (std::cin.eof())
                    return;
                std::cin.clear();
                skip_line();
                std::cout << "Invalid input. Example: 2 3 A\n";
                continue;
            }
            skip_line();

            switch (engine.play({row - 1, col - 1}, letter)) {
                case MoveResult::Ok:            break;
                case MoveResult::OutOfRange:    std::cout << "Row and column must be between 1 and 3.\n"; break;
                case MoveResult::CellTaken:     std::cout << "That cell is already taken.\n"; break;
                case MoveResult::InvalidLetter: std::cout << "The letter must be A-Z.\n"; break;
            }
        }

        print_board(engine.board());
        if (engine.status() == GameStatus::Won)
            std::cout << "Player " << engine.winner() << " wins with the word \""
                      << engine.winning_word() << "\"!\n";
        else
            std::cout << "Draw! The board is full and no valid word was formed.\n";
    }

private:
    static void print_board(const Board& b) {
        std::cout << "\n    1   2   3\n";
        for (int r = 0; r < Board::SIZE; ++r) {
            std::cout << r + 1 << "   ";
            for (int c = 0; c < Board::SIZE; ++c)
                std::cout << b.get({r, c}) << "   ";
            std::cout << "\n";
        }
        std::cout << "\n";
    }

    static void skip_line() {
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
};

// ---------- main ----------
int main(int argc, char* argv[]) {
    const std::string dict_path = (argc > 1) ? argv[1] : "dic.txt";
    try {
        Dictionary dict(dict_path);
        std::cout << "Loaded " << dict.size() << " three-letter words.\n";

        GameEngine engine(dict);
        ConsoleUI ui;
        ui.run(engine);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
