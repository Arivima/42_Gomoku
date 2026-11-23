#include "ui/labels.hpp"

#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "ai/search.hpp"

namespace Labels {

std::string colorName(Player player) { return player == Player::BLACK ? "Noir" : "Blanc"; }

std::string playerName(Seat seat, const GameConfig& config) {
    const bool first = (seat == Seat::FIRST);
    switch (config.mode) {
        case GameMode::HUMAN_VS_AI:
            return seat == config.humanSeat ? "Humain" : "IA";
        case GameMode::AI_VS_AI:
            return first ? "IA 1" : "IA 2";
        case GameMode::HUMAN_VS_HUMAN:
            break;
    }
    return first ? "Joueur 1" : "Joueur 2";
}

std::string players(const Game& game, const GameConfig& config) {
    if (!game.areColorsSettled()) return "à choisir";
    const int afterOpening = Gomoku::CELL_COUNT;
    return playerName(game.seatOf(afterOpening, Player::BLACK), config) + " / " +
           playerName(game.seatOf(afterOpening, Player::WHITE), config);
}

std::string colorChoice(ColorChoice choice) {
    switch (choice) {
        case ColorChoice::BLACK:
            return "Jouer Noir";
        case ColorChoice::WHITE:
            return "Jouer Blanc";
        case ColorChoice::PLACE_TWO:
            return "Poser 2 pierres de plus";
    }
    return "";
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

// A search score for the player to move, in words: how soon the game is won or lost when the
// search saw it, otherwise by how much the position leans.
std::string scoreMeaning(int score) {
    const auto moves = [](int count) { return std::to_string(count) + (count > 1 ? " coups" : " coup"); };
    if (score > Search::WIN - 1000) return "gagne en " + moves((Search::WIN - score + 1) / 2);
    if (score < 1000 - Search::WIN) return "perd en " + moves((Search::WIN + score) / 2);
    if (score == 0) return "égal";
    return (score > 0 ? "avantage de " : "retard de ") + std::to_string(std::abs(score));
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
        case MoveFailReason::COLOR_CHOICE_PENDING:
            return "Choisissez d'abord une couleur";
        case MoveFailReason::NONE:
            break;
    }
    return "";
}

// Who is to act, or how the game ended.
std::string turn(const Game& game, const GameConfig& config) {
    switch (game.getStatus()) {
        case GameStatus::DRAW:
            return "Égalité";
        case GameStatus::BLACK_WINS:
            return "Noir gagne";
        case GameStatus::WHITE_WINS:
            return "Blanc gagne";
        case GameStatus::PLAYING:
            break;
    }
    const std::string actor = playerName(game.getSeatToAct(), config);
    return game.getChooser() ? actor + " choisit sa couleur" : actor;
}

// Each stone played is one turn: "Tour 12" is the 12th move of the game, being played or last played.
std::string turnNumber(const Game& game) {
    return "Tour " + std::to_string(game.getMoveCount() + (game.isGameOver() ? 0 : 1));
}

std::string gameOver(const Game& game) {
    const auto& win = game.getWinInfo();
    if (!win) return "Le plateau est plein : égalité !";
    const std::string winner = colorName(win->winner);
    return win->byCaptureWin ? winner + " gagne par capture ! (10 pierres)" : winner + " gagne par alignement !";
}

// What a pending five means. With the coach, also how to answer it.
std::string endgameWarning(Player aligner, bool withAdvice) {
    const std::string winner = colorName(aligner);
    const std::string defender = colorName(opponent(aligner));
    std::string text =
        winner + " a aligné 5 pierres. " + defender + " a un tour pour casser l'alignement par une capture.";
    if (withAdvice)
        text += " Les cases violettes sont les captures qui le cassent, ou qui amènent " + defender + " à " +
                std::to_string(Gomoku::CAPTURE_WIN) + " pierres capturées. Sinon, " + winner + " gagne.";
    return text;
}

std::string openingHint(const Game& game, const GameConfig& config) {
    const int moves = game.getMoveCount();
    const OpeningRule rule = game.getOpeningRule();
    if (game.isGameOver() || rule == OpeningRule::STANDARD) return "";
    if (rule == OpeningRule::PRO) {
        if (moves == 0) return "Noir pose sa première pierre au centre (" + coord(Rules::BOARD_CENTER) + ").";
        if (moves == 2)
            return "Noir pose sa deuxième pierre à " + std::to_string(Rules::PRO_MIN_DISTANCE) +
                   " cases ou plus du centre : hors du carré rouge.";
        return "";
    }
    const std::string first = playerName(Seat::FIRST, config), second = playerName(Seat::SECOND, config);
    if (moves < 3)
        return first + " pose 3 pierres : noire, blanche, noire. Puis " + second +
               (rule == OpeningRule::SWAP2
                    ? " choisit sa couleur, ou pose 2 pierres de plus et laisse " + first + " choisir."
                    : " choisit sa couleur.");
    if (const std::optional<Seat> chooser = game.getChooser())
        return playerName(*chooser, config) + " choisit sa couleur.";
    if (!game.areColorsSettled())
        return second + " pose 2 pierres de plus : blanche, puis noire. Puis " + first + " choisit sa couleur.";
    if (moves <= 5) return "Couleurs choisies (Noir / Blanc) : " + players(game, config) + ".";
    return "";
}

}  // namespace Labels
