#include "core/game.hpp"

#include <algorithm>
#include <utility>

Game::Game(const Board& start, Player toMove, OpeningRule rule) : m_board(start), m_rule(rule) {
    m_state.currentPlayer = toMove;
}

MoveFailReason Game::checkMoveValidity(Position pos) const {
    if (isGameOver()) return MoveFailReason::GAME_OVER;
    if (const MoveFailReason reason = Rules::checkMove(m_board, pos, m_state.currentPlayer);
        reason != MoveFailReason::NONE)
        return reason;
    return Rules::checkOpening(m_rule, getMoveCount(), pos);
}

std::optional<Position> Game::findLegalMoveNear(Position target) const {
    std::optional<Position> nearest;
    int nearestDistance = 0;
    for (Position pos : ALL_POSITIONS) {
        const int dx = pos.x - target.x, dy = pos.y - target.y;
        const int distance = dx * dx + dy * dy;
        if ((!nearest || distance < nearestDistance) && checkMoveValidity(pos) == MoveFailReason::NONE) {
            nearest = pos;
            nearestDistance = distance;
        }
    }
    return nearest;
}

MoveResult Game::makeMove(Position pos) {
    MoveFailReason reason = checkMoveValidity(pos);
    if (reason == MoveFailReason::NONE && getChooser()) reason = MoveFailReason::COLOR_CHOICE_PENDING;
    if (reason != MoveFailReason::NONE) return {reason};
    m_redoStack.clear();
    return applyMove(pos, std::chrono::system_clock::now());
}

bool Game::undoMove() {
    if (std::optional<ColorChoice>* choice = choiceMadeNow()) {
        choice->reset();
        return true;
    }
    if (m_history.empty()) return false;
    const MoveRecord move = m_history.back();
    Rules::revertMove(m_board, move.pos, move.player, move.captured);
    m_state = m_statesBefore.back();
    m_history.pop_back();
    m_statesBefore.pop_back();
    m_redoStack.push_back(move);
    return true;
}

bool Game::redoMove() {
    if (m_redoStack.empty() || getChooser()) return false;
    const MoveRecord move = m_redoStack.back();
    m_redoStack.pop_back();
    applyMove(move.pos, move.timestamp);
    return true;
}

// The choice made at the current move count, if any: undo removes it before the stone played before it.
std::optional<ColorChoice>* Game::choiceMadeNow() {
    const int moves = getMoveCount();
    if (moves == 5 && m_state.secondChoice) return &m_state.secondChoice;
    if (moves == 3 && m_state.firstChoice) return &m_state.firstChoice;
    return nullptr;
}

std::optional<Seat> Game::getChooser() const {
    if (!isSwapRule() || isGameOver()) return std::nullopt;
    const int moves = getMoveCount();
    if (moves == 3 && !m_state.firstChoice) return Seat::SECOND;
    if (moves == 5 && m_state.firstChoice == ColorChoice::PLACE_TWO && !m_state.secondChoice) return Seat::FIRST;
    return std::nullopt;
}

std::vector<ColorChoice> Game::getChoiceOptions() const {
    if (!getChooser()) return {};
    if (m_rule == OpeningRule::SWAP2 && !m_state.firstChoice)
        return {ColorChoice::BLACK, ColorChoice::WHITE, ColorChoice::PLACE_TWO};
    return {ColorChoice::BLACK, ColorChoice::WHITE};
}

bool Game::choose(ColorChoice choice) {
    const std::vector<ColorChoice> options = getChoiceOptions();
    if (std::find(options.begin(), options.end(), choice) == options.end()) return false;
    (m_state.firstChoice ? m_state.secondChoice : m_state.firstChoice) = choice;
    return true;
}

bool Game::areColorsSettled() const {
    if (!isSwapRule()) return true;
    return m_state.secondChoice || (m_state.firstChoice && m_state.firstChoice != ColorChoice::PLACE_TWO);
}

Seat Game::seatOf(int moveIndex, Player color) const {
    if (isSwapRule() && moveIndex < 3) return Seat::FIRST;
    if (m_state.firstChoice == ColorChoice::PLACE_TWO && moveIndex < 5) return Seat::SECOND;
    if (!isSwapRule() || !areColorsSettled()) return color == Player::BLACK ? Seat::FIRST : Seat::SECOND;
    // The last chooser took a color, the other player has the other one.
    const Seat chooser = m_state.secondChoice ? Seat::FIRST : Seat::SECOND;
    const ColorChoice taken = m_state.secondChoice ? *m_state.secondChoice : *m_state.firstChoice;
    const Player chosen = taken == ColorChoice::BLACK ? Player::BLACK : Player::WHITE;
    return color == chosen ? chooser : otherSeat(chooser);
}

Seat Game::getSeatToAct() const {
    if (const std::optional<Seat> chooser = getChooser()) return *chooser;
    return seatOf(getMoveCount(), m_state.currentPlayer);
}

MoveResult Game::applyMove(Position pos, Timestamp timestamp) {
    const Player player = m_state.currentPlayer;
    m_statesBefore.push_back(m_state);
    std::vector<Position> captured = Rules::applyMove(m_board, pos, player);

    MoveResult result;
    result.captureOccurred = !captured.empty();
    m_history.push_back({pos, player, std::move(captured), timestamp});
    resolveMove(pos, player, result);
    return result;
}

// Decides what the move `player` just played at `pos` leads to:
// a win, an endgame-capture turn for the opponent, a draw, or simply the next turn.
void Game::resolveMove(Position pos, Player player, MoveResult& result) {
    // The opponent aligned five last turn: this move was the answer.
    if (const std::optional<WinInfo> pending = std::exchange(m_state.pendingWin, std::nullopt)) {
        if (m_board.getCaptures(player) >= Gomoku::CAPTURE_WIN) {
            declareWinner({player, {}, true});
            return;
        }
        if (std::optional<Line> five = Rules::findFive(m_board, pending->winner)) {
            declareWinner({pending->winner, *five, false});
            return;
        }
        // The five was broken: the game goes on and this move is judged on its own.
    }

    if (m_board.getCaptures(player) >= Gomoku::CAPTURE_WIN) {
        declareWinner({player, {}, true});
        return;
    }

    if (std::optional<Line> five = Rules::findFiveThrough(m_board, pos, player)) {
        const WinInfo win{player, *five, false};
        if (!Rules::hasEndgameCapture(m_board, opponent(player))) {
            declareWinner(win);
            return;
        }
        m_state.pendingWin = win;
        result.endgameCaptureActive = true;
    }
    m_state.currentPlayer = opponent(player);
    // Nowhere to play (board full, or only forbidden double-threes left): nobody can win any more.
    if (!m_state.pendingWin && !findLegalMoveNear(Rules::BOARD_CENTER)) m_state.status = GameStatus::DRAW;
}

void Game::declareWinner(WinInfo win) {
    m_state.status = (win.winner == Player::BLACK) ? GameStatus::BLACK_WINS : GameStatus::WHITE_WINS;
    m_state.winInfo = std::move(win);
}
