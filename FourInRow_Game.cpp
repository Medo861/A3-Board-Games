#include "FourInRow_Game.h"
#include <iostream>

FourInRowBoard::FourInRowBoard() : Board<char>(6, 7) {
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 7; j++)
            cells[i][j] = ' ';
}

int FourInRowBoard::lowest_empty_row(int col) const {
    if (col < 0 || col > 6) return -1;
    for (int r = 5; r >= 0; r--)
        if (cells[r][col] == ' ') return r;
    return -1;
}

bool FourInRowBoard::update_board(const bgf::Move<char>& m) {
    int col = m.get_y();
    int row = lowest_empty_row(col);
    if (row == -1) return false;
    cells[row][col] = m.get_symbol();
    return true;
}

bool FourInRowBoard::has_four(char s) const {
    int dr[4] = {0, 1, 1, 1};
    int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < 6; r++)
        for (int c = 0; c < 7; c++)
            for (int d = 0; d < 4; d++) {
                int count = 0;
                for (int k = 0; k < 4; k++) {
                    int rr = r + dr[d] * k;
                    int cc = c + dc[d] * k;
                    if (rr < 0 || rr > 5 || cc < 0 || cc > 6 || cells[rr][cc] != s) break;
                    count++;
                }
                if (count == 4) return true;
            }
    return false;
}

bool FourInRowBoard::is_win(const bgf::Player<char>& p) const {
    return has_four(p.get_symbol());
}

bool FourInRowBoard::is_draw(const bgf::Player<char>&) const {
    for (int c = 0; c < 7; c++)
        if (cells[0][c] == ' ') return false;
    return !has_four('X') && !has_four('O');
}

vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> result;
    for (int c = 0; c < 7; c++) {
        int r = lowest_empty_row(c);
        if (r != -1) result.push_back(bgf::Move<char>(r, c, symbol));
    }
    return result;
}

vector<vector<char>> FourInRowBoard::get_display_matrix() const {
    vector<vector<char>> m(6, vector<char>(7));
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 7; j++)
            m[i][j] = cells[i][j];
    return m;
}

optional<bgf::Move<char>> FourInRowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    cout << player.get_name() << " (" << player.get_symbol() << "), choose a column (1-7): ";
    if (!(cin >> col)) return nullopt;
    return bgf::Move<char>(0, col - 1, player.get_symbol());
}

void FourInRowConsoleUI::display_board_matrix(const vector<vector<char>>& m) const {
    cout << "\n  1   2   3   4   5   6   7\n";
    for (auto& row : m) {
        for (char c : row)
            cout << "| " << c << " ";
        cout << "|\n";
    }
    cout << "+---+---+---+---+---+---+---+\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInRowConsoleUI::setup_players() {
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