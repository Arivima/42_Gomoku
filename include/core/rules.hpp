#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "core/board.hpp"

enum class MoveFailReason {
    NONE,
    GAME_OVER,
    OUT_OF_BOUNDS,
    OCCUPIED,
    DOUBLE_THREE,
    PRO_CENTER,
    PRO_TOO_CLOSE,
    COLOR_CHOICE_PENDING,
};

// Opening rules (subject bonus). PRO restricts where Black's first two stones go;
// SWAP and SWAP2 let the second player choose their color after the first stones (see Game).
enum class OpeningRule { STANDARD, PRO, SWAP, SWAP2 };

using Line = std::vector<Position>;

// Game rules as free functions on a board. Only applyMove/revertMove modify it.
namespace Rules {

// Why `player` cannot play at `pos`, or NONE if the move is legal (whose turn it is is not checked).
MoveFailReason checkMove(const Board& board, Position pos, Player player);

// Places the stone, removes the captured pairs and updates the capture count.
// Returns the captured stones.
std::vector<Position> applyMove(Board& board, Position pos, Player player);

// Exact inverse of applyMove.
void revertMove(Board& board, Position pos, Player player, const std::vector<Position>& captured);

// Pro opening: Black's first stone (move 0) goes on the centre, Black's second stone (move 2)
// at least PRO_MIN_DISTANCE intersections away from it. NONE for any other rule or move.
inline constexpr Position BOARD_CENTER{Gomoku::BOARD_SIZE / 2, Gomoku::BOARD_SIZE / 2};
inline constexpr int PRO_MIN_DISTANCE = 3;
MoveFailReason checkOpening(OpeningRule rule, int moveIndex, Position pos);

// Opponent stones captured if `player` plays at `pos`: each pair flanked as  player opp opp player.
std::vector<Position> findCaptures(const Board& board, Position pos, Player player);

// True if playing at `pos` creates two or more free-threes at once.
// A free-three is three stones that one more stone turns into an open four (.XXXX.).
bool isDoubleThree(const Board& board, Position pos, Player player);
// The same rule on any board representation (the AI has its own): `cellAt` reads an on-board cell.
using CellReader = std::function<Cell(Position)>;
bool isDoubleThree(const CellReader& cellAt, Position pos, Player player);

// The line of 5+ stones of `player` passing through `pos`, if any.
std::optional<Line> findFiveThrough(const Board& board, Position pos, Player player);

// Any line of 5+ stones of `player` on the board.
std::optional<Line> findFive(const Board& board, Player player);

// Endgame capture rule: after the opponent aligned five, the cells where `defender` can play a
// capture that either breaks every five of the opponent or brings `defender` to CAPTURE_WIN.
std::vector<Position> findEndgameCaptures(const Board& board, Player defender);
inline bool hasEndgameCapture(const Board& board, Player defender) {
    return !findEndgameCaptures(board, defender).empty();
}

// Coach: what threatens `perspective` on the next move.
struct Threats {
    std::vector<Position> stones;        // opponent stones in an open three or a four
    std::vector<Position> captureCells;  // empty cells where the opponent would capture a pair of `perspective`
};
Threats findThreats(const Board& board, Player perspective);

}  // namespace Rules
