#include "Pyramid_Game.h"
#include <iostream>

static const int lines[7][3][2] = {
    {{1,1},{1,2},{1,3}},
    {{2,0},{2,1},{2,2}}, {{2,1},{2,2},{2,3}}, {{2,2},{2,3},{2,4}},
    {{0,2},{1,2},{2,2}},
    {{0,2},{1,1},{2,0}}, {{0,2},{1,3},{2,4}}
};

PyramidBoard::PyramidBoard() : Board<char>(3, 5) {
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 5; j++)
            cells[i][j] = ' ';
}

bool PyramidBoard::is_cell(int r, int c) {
    return r >= 0 && r <= 2 && c >= 2 - r && c <= 2 + r;
}

bool PyramidBoard::update_board(const bgf::Move<char>& m) {
    int r = m.get_x();
    int c = m.get_y();
    char s = m.get_symbol();

    if (!is_cell(r, c)) return false;
    if (cells[r][c] != ' ') return false;
    if (s != 'X' && s != 'O') return false;

    cells[r][c] = s;
    moves++;
    return true;
}

bool PyramidBoard::has_line(char s) const {
    for (auto& line : lines)
        if (cells[line[0][0]][line[0][1]] == s &&
            cells[line[1][0]][line[1][1]] == s &&
            cells[line[2][0]][line[2][1]] == s)
            return true;
    return false;
}

bool PyramidBoard::is_win(const bgf::Player<char>& p) const {
    return has_line(p.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>&) const {
    return moves == 9 && !has_line('X') && !has_line('O');
}

vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> result;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 5; j++)
            if (is_cell(i, j) && cells[i][j] == ' ')
                result.push_back(bgf::Move<char>(i, j, symbol));
    return result;
}

vector<vector<char>> PyramidBoard::get_display_matrix() const {
    vector<vector<char>> m(3, vector<char>(5));
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 5; j++)
            m[i][j] = cells[i][j];
    return m;
}

optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int n;
    cout << player.get_name() << " (" << player.get_symbol() << "), choose a cell number (1-9): ";
    if (!(cin >> n)) return nullopt;

    int r = -1, c = -1;
    if (n == 1) { r = 0; c = 2; }
    else if (n >= 2 && n <= 4) { r = 1; c = n - 1; }
    else if (n >= 5 && n <= 9) { r = 2; c = n - 5; }
    return bgf::Move<char>(r, c, player.get_symbol());
}

void PyramidConsoleUI::display_board_matrix(const vector<vector<char>>& m) const {
    int first[3] = {1, 2, 5};
    cout << "\n";
    for (int i = 0; i < 3; i++) {
        string indent((2 - i) * 4, ' ');
        cout << indent;
        for (int k = 0; k < 2 * i + 1; k++) cout << "+---";
        cout << "+\n" << indent;
        for (int j = 2 - i; j <= 2 + i; j++) {
            char shown = m[i][j];
            if (shown == ' ') shown = '0' + first[i] + (j - (2 - i));
            cout << "| " << shown << " ";
        }
        cout << "|\n";
    }
    cout << "+---+---+---+---+---+\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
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
