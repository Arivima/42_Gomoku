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

// The two players, whatever their colors: FIRST started the game, SECOND answered.
// Under Swap / Swap2 the colors are only settled after the first stones, by a color choice.
enum class Seat { FIRST, SECOND };
inline Seat otherSeat(Seat seat) { return seat == Seat::FIRST ? Seat::SECOND : Seat::FIRST; }

// Answer to a color choice. PLACE_TWO (Swap2, first choice only): place a white then a black
// stone, and hand the choice over to the other player.
enum class ColorChoice { BLACK, WHITE, PLACE_TWO };

struct MoveRecord {
    Position pos;
    Player player;
    std::vector<Position> captured;
    Timestamp timestamp;
};

// A game in progress: the board, whose turn it is, the outcome, the move history (undo/redo)
// and the opening (Pro placement, Swap / Swap2 color choices).
//
// Swap: FIRST places 3 stones (black, white, black), then SECOND chooses a color.
// Swap2: same, but SECOND may instead place 2 more stones (white, black) and let FIRST choose.
// The game then goes on with White to move.
class Game {
public:
    explicit Game(const Board& start = Board{}, Player toMove = Player::BLACK,
                  OpeningRule rule = OpeningRule::STANDARD);

    MoveFailReason checkMoveValidity(Position pos) const;
    // The legal move closest to `target`, nullopt if there is none.
    std::optional<Position> findLegalMoveNear(Position target) const;
    MoveResult makeMove(Position pos);
    bool undoMove();  // a color choice is undone on its own, before the stone played before it
    bool redoMove();  // never past a pending color choice

    // Swap / Swap2: who must choose a color now, and their options; nullopt / empty when no choice is due.
    std::optional<Seat> getChooser() const;
    std::vector<ColorChoice> getChoiceOptions() const;
    bool choose(ColorChoice choice);  // false if that choice is not due

    // Who places stone `moveIndex` (0-based) of `color`; who acts now (moves or chooses).
    Seat seatOf(int moveIndex, Player color) const;
    Seat getSeatToAct() const;
    // False until Swap / Swap2 settled the colors.
    bool areColorsSettled() const;

    const Board& getBoard() const { return m_board; }
    OpeningRule getOpeningRule() const { return m_rule; }
    int getMoveCount() const { return static_cast<int>(m_history.size()); }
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
        std::optional<WinInfo> pendingWin;        // five aligned, waiting for the opponent's answer
        std::optional<ColorChoice> firstChoice;   // SECOND's choice after 3 stones (Swap, Swap2)
        std::optional<ColorChoice> secondChoice;  // FIRST's choice after 5 stones (Swap2 after PLACE_TWO)
    };

    Board m_board;
    OpeningRule m_rule;
    State m_state;
    std::vector<MoveRecord> m_history;
    std::vector<State> m_statesBefore;  // m_statesBefore[i] = state before m_history[i]
    std::vector<MoveRecord> m_redoStack;

    bool isSwapRule() const { return m_rule == OpeningRule::SWAP || m_rule == OpeningRule::SWAP2; }
    std::optional<ColorChoice>* choiceMadeNow();
    MoveResult applyMove(Position pos, Timestamp timestamp);
    void resolveMove(Position pos, Player player, MoveResult& result);
    void declareWinner(WinInfo win);
};
