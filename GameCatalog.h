#pragma once

#include "GameSession.h"
#include <memory>
#include <string>
#include <vector>

struct GameInfo {
    std::string title;
    bool has_smart_player;
};

const std::vector<GameInfo>& game_list();

std::unique_ptr<SessionBase> create_session(int game_index, bgf::PlayerType first, bgf::PlayerType second);
