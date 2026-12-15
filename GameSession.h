#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

enum class InputMode {
    CELL,
    COLUMN,
    PIECE,
    CHOICE
};

inline std::string to_text(char value) {
    if (value == ' ' || value == '.') return "";
    return std::string(1, value);
}

inline std::string to_text(int value) {
    if (value == 0) return "";
    return std::to_string(value);
}

class SessionBase {
public:
    virtual ~SessionBase() = default;

    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual bool cell_exists(int r, int c) const = 0;
    virtual std::string cell_text(int r, int c) const = 0;
    virtual std::vector<std::string> options() const = 0;
    virtual void click(int r, int c, int option) = 0;
    virtual bool computer_to_move() const = 0;
    virtual void computer_turn() = 0;
    virtual bool is_over() const = 0;
    virtual std::string status() const = 0;
};

template <typename T>
class Session : public SessionBase {
public:
    using Exists = std::function<bool(int, int)>;
    using Choices = std::function<std::vector<T>(const bgf::Board<T>&, const bgf::Player<T>&)>;
    using Info = std::function<std::string(const bgf::Board<T>&)>;

    Session(std::shared_ptr<bgf::Board<T>> b, std::array<std::shared_ptr<bgf::Player<T>>, 2> p, InputMode m)
        : board(b), engine(b, p, nullptr), mode(m) {
    }

    void set_exists(Exists f) { exists = f; }
    void set_choices(Choices f) { choices = f; }
    void set_info(Info f) { info = f; }

    int rows() const override {
        return static_cast<int>(board->get_display_matrix().size());
    }

    int cols() const override {
        return static_cast<int>(board->get_display_matrix()[0].size());
    }

    bool cell_exists(int r, int c) const override {
        return !exists || exists(r, c);
    }

    std::string cell_text(int r, int c) const override {
        std::string text = to_text(board->get_display_matrix()[r][c]);
        if (selected && selected->first == r && selected->second == c) {
            return "[" + text + "]";
        }
        return text;
    }

    std::vector<std::string> options() const override {
        std::vector<std::string> result;
        if (mode != InputMode::CHOICE || !choices) return result;

        for (T value : choices(*board, engine.get_current_player())) {
            result.push_back(to_text(value));
        }
        return result;
    }

    void click(int r, int c, int option) override {
        if (is_over() || computer_to_move()) return;

        const bgf::Player<T>& player = engine.get_current_player();
        T symbol = player.get_symbol();

        if (mode == InputMode::CELL) {
            engine.submit_move(bgf::Move<T>(r, c, symbol));
        }
        else if (mode == InputMode::COLUMN) {
            engine.submit_move(bgf::Move<T>(0, c, symbol));
        }
        else if (mode == InputMode::PIECE) {
            click_piece(r, c, symbol);
        }
        else {
            std::vector<T> list = choices(*board, player);
            if (option < 0 || option >= static_cast<int>(list.size())) return;
            engine.submit_move(bgf::Move<T>(r, c, list[option]));
        }
    }

    bool computer_to_move() const override {
        return !is_over() && engine.get_current_player().get_type() != bgf::PlayerType::HUMAN;
    }

    void computer_turn() override {
        if (computer_to_move()) {
            engine.step_ai();
        }
    }

    bool is_over() const override {
        return engine.get_status() != bgf::GameStatus::IN_PROGRESS;
    }

    std::string status() const override {
        std::string text;
        if (is_over()) {
            text = engine.get_status_message();
        }
        else {
            text = "Turn: " + engine.get_current_player().get_name();
        }

        if (info) text += "   " + info(*board);
        if (selected && !is_over()) text += "   (choose where to move)";
        return text;
    }

private:
    std::shared_ptr<bgf::Board<T>> board;
    bgf::GameEngine<T> engine;
    InputMode mode;
    Exists exists;
    Choices choices;
    Info info;
    std::optional<std::pair<int, int>> selected;

    void click_piece(int r, int c, T symbol) {
        if (board->get_display_matrix()[r][c] == symbol) {
            selected = std::make_pair(r, c);
            return;
        }

        if (!selected) return;

        if (engine.submit_move(bgf::Move<T>(r, c, symbol, selected->first, selected->second))) {
            selected.reset();
        }
    }
};
