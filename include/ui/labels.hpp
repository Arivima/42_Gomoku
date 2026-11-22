#pragma once

#include <string>

#include "app/game_config.hpp"
#include "core/game.hpp"

// Every user-facing text derived from game data, in one place.
namespace Labels {

inline constexpr const char* ENDGAME_CAPTURE_MESSAGE =
    "Cinq pierres alignées : l'adversaire a un tour pour casser l'alignement par une capture.";

std::string colorName(Player player);                             // "Noir" / "Blanc"
std::string playerName(Player player, const GameConfig& config);  // "Joueur 1" / "Humain" / "IA"...
std::string gameMode(GameMode mode);                              // "Humain contre IA"
std::string openingRule(OpeningRule rule);                        // "Swap2"
std::string column(int x);                                        // "A".."S"
std::string coord(Position pos);                                  // "H12"
std::string time(Timestamp timestamp);
std::string duration(float ms);                 // "0,4 ms", "128 ms"                            // "17:05:42"
std::string failReason(MoveFailReason reason);  // "Double-trois interdit"
std::string turn(const Game& game, const GameConfig& config);  // "Tour 12  ·  IA (Blanc)", "Noir gagne !  ·  tour 37"
std::string gameOver(const Game& game);
std::string endgameWarning(Player aligner);  // who aligned, what the opponent may still do                        //
                                             // "Noir gagne par alignement !"

}  // namespace Labels
