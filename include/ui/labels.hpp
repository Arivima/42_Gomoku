#pragma once

#include <string>

#include "app/game_config.hpp"
#include "core/game.hpp"

// Every user-facing text derived from game data, in one place.
namespace Labels {

inline constexpr const char* ENDGAME_CAPTURE_MESSAGE =
    "Cinq pierres alignées : l'adversaire a un tour pour casser l'alignement par une capture.";

std::string colorName(Player player);                             // "Noir" / "Blanc"
std::string playerName(Seat seat, const GameConfig& config);      // "Joueur 1" / "Humain" / "IA 2"...
std::string players(const Game& game, const GameConfig& config);  // who plays Black / White: "Humain / IA"
std::string colorChoice(ColorChoice choice);                      // "Jouer Noir"
std::string gameMode(GameMode mode);                              // "Humain contre IA"
std::string openingRule(OpeningRule rule);                        // "Swap2"
std::string column(int x);                                        // "A".."S"
std::string coord(Position pos);                                  // "H12"
std::string time(Timestamp timestamp);                            // "17:05:42"
std::string duration(float ms);                                   // "0,4 ms", "128 ms"
std::string scoreMeaning(int score);                              // "gagne en 3 coups", "avantage de 120", "égal"
std::string number(long long value);                              // "12 345"
std::string failReason(MoveFailReason reason);                    // "Double-trois interdit"
std::string turn(const Game& game, const GameConfig& config);     // "Joueur 2", "IA choisit sa couleur", "Noir gagne"
std::string turnNumber(const Game& game);                         // "Tour 12"
std::string gameOver(const Game& game);                           // "Noir gagne par alignement !"
std::string endgameWarning(Player aligner, bool withAdvice);      // who aligned, what the opponent may still do
std::string openingHint(const Game& game, const GameConfig& config);  // what the opening expects now, or ""

}  // namespace Labels
