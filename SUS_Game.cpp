#include "SUS_Game.h"
#include <cctype>
#include <iostream>

static const int lines[8][3][2] = {
    {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
    {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
    {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
};

SUSBoard::SUSBoard() : Board<char>(3, 3) {
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            cells[i][j] = ' ';
}

int SUSBoard::count_sus(int r, int c) const {
    int count = 0;
    for (auto& line : lines) {
        bool has_cell = false;
        for (auto& pos : line)
            if (pos[0] == r && pos[1] == c) has_cell = true;
        if (!has_cell) continue;

        if (cells[line[0][0]][line[0][1]] == 'S' &&
            cells[line[1][0]][line[1][1]] == 'U' &&
            cells[line[2][0]][line[2][1]] == 'S')
            count++;
    }
    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& m) {
    int r = m.get_x();
    int c = m.get_y();
    char letter = m.get_symbol();

    if (r < 0 || r > 2 || c < 0 || c > 2) return false;
    if (cells[r][c] != ' ') return false;
    if (letter != 'S' && letter != 'U') return false;

    cells[r][c] = letter;
    scores[moves % 2] += count_sus(r, c);
    moves++;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& p) const {
    int me = player_index(p);
    return is_full() && scores[me] > scores[1 - me];
}

bool SUSBoard::is_lose(const bgf::Player<char>& p) const {
    int me = player_index(p);
    return is_full() && scores[me] < scores[1 - me];
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return is_full() && scores[0] == scores[1];
}

vector<bgf::Move<char>> SUSBoard::get_valid_moves(char) const {
    vector<bgf::Move<char>> result;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (cells[i][j] == ' ') {
                result.push_back(bgf::Move<char>(i, j, 'S'));
                result.push_back(bgf::Move<char>(i, j, 'U'));
            }
    return result;
}

vector<vector<char>> SUSBoard::get_display_matrix() const {
    vector<vector<char>> m(3, vector<char>(3));
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            m[i][j] = cells[i][j];
    return m;
}

optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    char letter;
    cout << player.get_name() << ", enter row, column and letter (S/U): ";
    if (!(cin >> r >> c >> letter)) return nullopt;
    return bgf::Move<char>(r - 1, c - 1, toupper(letter));
}

void SUSConsoleUI::display_board_matrix(const vector<vector<char>>& m) const {
    cout << "\n    1   2   3\n";
    for (int i = 0; i < 3; i++) {
        cout << "  +---+---+---+\n" << i + 1 << " ";
        for (int j = 0; j < 3; j++)
            cout << "| " << m[i][j] << " ";
        cout << "|\n";
    }
    cout << "  +---+---+---+\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}