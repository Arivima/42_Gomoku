#include "ui/labels.hpp"

#include <ctime>
#include <iomanip>
#include <sstream>

namespace Labels {

std::string colorName(Player player) { return player == Player::BLACK ? "Black" : "White"; }

std::string playerName(Player player, const GameConfig& config) {
    if (config.mode == GameMode::HUMAN_VS_AI) return player == config.humanColor ? "Human" : "AI";
    return player == Player::BLACK ? "Player 1" : "Player 2";
}

std::string gameMode(GameMode mode) { return mode == GameMode::HUMAN_VS_AI ? "Human vs AI" : "Human vs Human"; }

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
    out << std::put_time(&local, "%Y%m%d %H:%M");
    return out.str();
}

std::string failReason(MoveFailReason reason) {
    switch (reason) {
        case MoveFailReason::OCCUPIED:
            return "That cell is already occupied.";
        case MoveFailReason::OUT_OF_BOUNDS:
            return "Move is outside the board.";
        case MoveFailReason::DOUBLE_THREE:
            return "Forbidden: double-three.";
        case MoveFailReason::GAME_OVER:
            return "The game is over.";
        case MoveFailReason::NONE:
            break;
    }
    return "";
}

std::string turn(const Game& game, const GameConfig& config) {
    switch (game.getStatus()) {
        case GameStatus::DRAW:
            return "Draw!";
        case GameStatus::BLACK_WINS:
            return "Black wins!";
        case GameStatus::WHITE_WINS:
            return "White wins!";
        case GameStatus::PLAYING:
            break;
    }
    const Player player = game.getCurrentPlayer();
    return playerName(player, config) + " (" + colorName(player) + ")";
}

std::string gameOver(const Game& game) {
    const auto& win = game.getWinInfo();
    if (!win) return "The board is full — draw!";
    const std::string winner = colorName(win->winner);
    return win->byCaptureWin ? winner + " wins by capture! (10 stones)" : winner + " wins by alignment!";
}

}  // namespace Labels
