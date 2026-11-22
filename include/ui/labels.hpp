#pragma once

#include <string>

#include "app/game_config.hpp"
#include "core/game.hpp"

// Every user-facing text derived from game data, in one place.
namespace Labels {

inline constexpr const char* ENDGAME_CAPTURE_MESSAGE =
    "Player aligned five stones — opponent may still break the line by capture.";

std::string colorName(Player player);                             // "Black" / "White"
std::string playerName(Player player, const GameConfig& config);  // "Player 1" / "Human" / "AI"...
std::string gameMode(GameMode mode);                              // "Human vs AI"
std::string openingRule(OpeningRule rule);                        // "Swap2"
std::string column(int x);                                        // "A".."S"
std::string coord(Position pos);                                  // "H12"
std::string time(Timestamp timestamp);                            // "20261122 17:05"
std::string failReason(MoveFailReason reason);                    // "Forbidden: double-three."
std::string turn(const Game& game, const GameConfig& config);     // "AI (White)", "Black wins!"
std::string gameOver(const Game& game);                           // "Black wins by alignment!"

}  // namespace Labels
