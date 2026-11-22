#pragma once

#include "core/types.hpp"

enum class GameMode { HUMAN_VS_HUMAN, HUMAN_VS_AI, AI_VS_AI };

inline bool involvesAi(GameMode mode) { return mode != GameMode::HUMAN_VS_HUMAN; }

// Selectable on the start screen but not enforced yet (future ticket).
enum class OpeningRule { STANDARD, PRO, SWAP, SWAP2 };

// What the players chose on the start screen.
struct GameConfig {
    GameMode mode = GameMode::HUMAN_VS_HUMAN;
    Player humanColor = Player::BLACK;  // HUMAN_VS_AI only: Black plays first
    OpeningRule openingRule = OpeningRule::STANDARD;
};
