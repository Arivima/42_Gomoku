#pragma once

#include "core/game.hpp"

enum class GameMode { HUMAN_VS_HUMAN, HUMAN_VS_AI, AI_VS_AI };

inline bool involvesAi(GameMode mode) { return mode != GameMode::HUMAN_VS_HUMAN; }

// What the players chose on the start screen.
struct GameConfig {
    GameMode mode = GameMode::HUMAN_VS_HUMAN;
    Seat humanSeat = Seat::FIRST;  // HUMAN_VS_AI only: FIRST starts (with Black unless Swap changes it)
    OpeningRule openingRule = OpeningRule::STANDARD;
};
