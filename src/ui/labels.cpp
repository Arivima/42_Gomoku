#include "ui/labels.hpp"

#include <ctime>
#include <iomanip>
#include <sstream>

namespace Labels {

std::string colorName(Player player) { return player == Player::BLACK ? "Noir" : "Blanc"; }

std::string playerName(Player player, const GameConfig& config) {
    if (config.mode == GameMode::AI_VS_AI) return "IA";
    if (config.mode == GameMode::HUMAN_VS_AI) return player == config.humanColor ? "Humain" : "IA";
    return player == Player::BLACK ? "Joueur 1" : "Joueur 2";
}

std::string gameMode(GameMode mode) {
    switch (mode) {
        case GameMode::HUMAN_VS_HUMAN:
            return "Humain contre humain";
        case GameMode::HUMAN_VS_AI:
            return "Humain contre IA";
        case GameMode::AI_VS_AI:
            return "IA contre IA";
    }
    return "";
}

std::string openingRule(OpeningRule rule) {
    switch (rule) {
        case OpeningRule::STANDARD:
            return "Standard";
        case OpeningRule::PRO:
            return "Pro";
        case OpeningRule::SWAP:
            return "Swap";
        case OpeningRule::SWAP2:
            return "Swap2";
    }
    return "";
}

std::string column(int x) { return std::string(1, static_cast<char>('A' + x)); }

std::string coord(Position pos) { return column(pos.x) + std::to_string(pos.y + 1); }

std::string time(Timestamp timestamp) {
    const std::time_t t = std::chrono::system_clock::to_time_t(timestamp);
    std::tm local{};
    localtime_r(&t, &local);
    std::ostringstream out;
    out << std::put_time(&local, "%H:%M:%S");
    return out.str();
}

std::string duration(float ms) {
    std::ostringstream out;
    if (ms < 10.f)
        out << static_cast<int>(ms) << ',' << static_cast<int>(ms * 10.f) % 10;  // French decimal comma
    else
        out << static_cast<int>(ms + 0.5f);
    out << " ms";
    return out.str();
}

std::string number(long long value) {
    std::string digits = std::to_string(value);
    for (int i = static_cast<int>(digits.size()) - 3; i > (value < 0 ? 1 : 0); i -= 3) digits.insert(i, " ");
    return digits;
}

std::string failReason(MoveFailReason reason) {
    switch (reason) {
        case MoveFailReason::OCCUPIED:
            return "Case déjà occupée";
        case MoveFailReason::OUT_OF_BOUNDS:
            return "Hors du plateau";
        case MoveFailReason::DOUBLE_THREE:
            return "Double-trois interdit";
        case MoveFailReason::GAME_OVER:
            return "Partie terminée";
        case MoveFailReason::PRO_CENTER:
            return "Règle Pro : premier coup au centre";
        case MoveFailReason::PRO_TOO_CLOSE:
            return "Règle Pro : trop près du centre";
        case MoveFailReason::NONE:
            break;
    }
    return "";
}

// Each stone played is one turn: "Tour 12" is the 12th move of the game.
std::string turn(const Game& game, const GameConfig& config) {
    const int played = static_cast<int>(game.getMoveHistory().size());
    switch (game.getStatus()) {
        case GameStatus::DRAW:
            return "Égalité !  ·  tour " + std::to_string(played);
        case GameStatus::BLACK_WINS:
            return "Noir gagne !  ·  tour " + std::to_string(played);
        case GameStatus::WHITE_WINS:
            return "Blanc gagne !  ·  tour " + std::to_string(played);
        case GameStatus::PLAYING:
            break;
    }
    const Player player = game.getCurrentPlayer();
    return "Tour " + std::to_string(played + 1) + "  ·  " + playerName(player, config) + " (" + colorName(player) + ")";
}

std::string gameOver(const Game& game) {
    const auto& win = game.getWinInfo();
    if (!win) return "Le plateau est plein : égalité !";
    const std::string winner = colorName(win->winner);
    return win->byCaptureWin ? winner + " gagne par capture ! (10 pierres)" : winner + " gagne par alignement !";
}

std::string endgameWarning(Player aligner) {
    const std::string winner = colorName(aligner);
    const std::string defender = colorName(opponent(aligner));
    return winner + " a aligné 5 pierres (cercles violets). " + defender +
           " a un seul tour pour casser l'alignement par une capture, ou atteindre " +
           std::to_string(Gomoku::CAPTURE_WIN) + " captures, en jouant sur une case violette. Sinon, " + winner +
           " gagne.";
}

std::string openingHint(const Game& game) {
    if (game.isGameOver() || game.getOpeningRule() != OpeningRule::PRO) return "";
    if (game.getMoveCount() == 0) return "Noir pose sa première pierre au centre (" + coord(Rules::BOARD_CENTER) + ").";
    if (game.getMoveCount() == 2)
        return "Noir pose sa deuxième pierre à " + std::to_string(Rules::PRO_MIN_DISTANCE) +
               " cases ou plus du centre : hors du carré rouge.";
    return "";
}

}  // namespace Labels
