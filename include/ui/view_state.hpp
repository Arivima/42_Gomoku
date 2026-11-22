#pragma once

#include <optional>
#include <string>

#include "core/types.hpp"

enum class Popup { NONE, ILLEGAL_MOVE, ENDGAME_CAPTURE, GAME_OVER, RULES, HISTORY };

// Interface-only state owned by the app (toggles, hover, open popup). Not part of the game.
struct ViewState {
    bool coachEnabled = false;
    bool debugEnabled = false;
    std::optional<Position> hoverPos;
    Popup popup = Popup::NONE;
    std::string popupMessage;
    int historyScroll = 0;
};
