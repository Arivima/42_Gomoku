#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "core/board.hpp"

// A candidate move and its score for the player to move (higher is better).
struct MoveScore {
    Position pos;
    int score;
};
using MoveScores = std::vector<MoveScore>;

// Scores every legal move of a position, best first.
// Placeholder one-ply heuristic: the minimax engine (branch mainhi) will replace
// scoreMoves() and return the same kind of list.
class AiEngine {
public:
    MoveScores scoreMoves(const Board& board, Player player) const;
    int searchDepth() const { return 1; }
};

// The move the AI plays: the highest score. nullopt when there is no legal move.
std::optional<Position> bestMove(const MoveScores& scores);

// The `count` best moves, best first.
MoveScores topMoves(const MoveScores& scores, std::size_t count);

// The moves the coach suggests, best first.
// For now the 3 best. Later: keep the moves above the first significant drop in score.
MoveScores selectSuggestions(const MoveScores& scores);
