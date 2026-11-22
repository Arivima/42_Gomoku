#pragma once

#include <chrono>
#include <optional>
#include <vector>

#include "core/board.hpp"
#include "core/rules.hpp"

using Timestamp = std::chrono::system_clock::time_point;

enum class GameStatus { PLAYING, BLACK_WINS, WHITE_WINS, DRAW };

struct MoveResult {
    MoveFailReason failReason = MoveFailReason::NONE;
    bool captureOccurred = false;
    bool endgameCaptureActive = false;  // a five was aligned; the opponent gets one turn to break it

    bool success() const { return failReason == MoveFailReason::NONE; }
};

struct WinInfo {
    Player winner = Player::NONE;
    Line stones;  // the winning alignment, empty for a win by capture
    bool byCaptureWin = false;
};

struct MoveRecord {
    Position pos;
    Player player;
    std::vector<Position> captured;
    Timestamp timestamp;
};

// A game in progress: the board, whose turn it is, the outcome, and the move history (undo/redo).
class Game {
public:
    explicit Game(const Board& start = Board{}, Player toMove = Player::BLACK);

    MoveFailReason checkMoveValidity(Position pos) const;
    MoveResult makeMove(Position pos);
    bool undoMove();
    bool redoMove();

    const Board& getBoard() const { return m_board; }
    Player getCurrentPlayer() const { return m_state.currentPlayer; }
    GameStatus getStatus() const { return m_state.status; }
    bool isGameOver() const { return m_state.status != GameStatus::PLAYING; }
    const std::optional<WinInfo>& getWinInfo() const { return m_state.winInfo; }
    bool isEndgamePending() const { return m_state.pendingWin.has_value(); }
    // The five waiting for the opponent's answer (endgame capture rule), if any.
    const std::optional<WinInfo>& getPendingWin() const { return m_state.pendingWin; }
    const std::vector<MoveRecord>& getMoveHistory() const { return m_history; }

private:
    // Everything a move changes besides the board. Saved before each move so undo is exact.
    struct State {
        Player currentPlayer = Player::BLACK;
        GameStatus status = GameStatus::PLAYING;
        std::optional<WinInfo> winInfo;
        std::optional<WinInfo> pendingWin;  // five aligned, waiting for the opponent's answer
    };

    Board m_board;
    State m_state;
    std::vector<MoveRecord> m_history;
    std::vector<State> m_statesBefore;  // m_statesBefore[i] = state before m_history[i]
    std::vector<MoveRecord> m_redoStack;

    MoveResult applyMove(Position pos, Timestamp timestamp);
    void resolveMove(Position pos, Player player, MoveResult& result);
    void declareWinner(WinInfo win);
};
