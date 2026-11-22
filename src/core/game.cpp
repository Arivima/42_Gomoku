#include "core/game.hpp"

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
    const MoveFailReason reason = checkMoveValidity(pos);
    if (reason != MoveFailReason::NONE) return {reason};
    m_redoStack.clear();
    return applyMove(pos, std::chrono::system_clock::now());
}

bool Game::undoMove() {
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
    if (m_redoStack.empty()) return false;
    const MoveRecord move = m_redoStack.back();
    m_redoStack.pop_back();
    applyMove(move.pos, move.timestamp);
    return true;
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
    } else if (m_board.isFull()) {
        m_state.status = GameStatus::DRAW;
        return;
    }
    m_state.currentPlayer = opponent(player);
}

void Game::declareWinner(WinInfo win) {
    m_state.status = (win.winner == Player::BLACK) ? GameStatus::BLACK_WINS : GameStatus::WHITE_WINS;
    m_state.winInfo = std::move(win);
}
