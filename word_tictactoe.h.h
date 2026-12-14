#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

// ==================== WordBoard ====================
// 3x3 board where each move places a letter (A-Z).
// A player wins when the move completes a 3-letter dictionary word
// on a row, column or diagonal that passes through that move.
class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = '.';

    std::shared_ptr<const std::unordered_set<std::string>> dictionary;
    int last_x = -1;
    int last_y = -1;

    std::string find_word_through(int x, int y) const;

public:
    explicit WordBoard(const std::string& dict_path = "dic.txt");

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// ==================== WordSmartPlayer ====================
// Simple AI: wins immediately when possible, otherwise picks a move
// that does not let the opponent win on the next turn.
class WordSmartPlayer : public bgf::Player<char> {
private:
    std::mt19937 rng{ std::random_device{}() };

public:
    WordSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ==================== WordConsoleUI ====================
class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
