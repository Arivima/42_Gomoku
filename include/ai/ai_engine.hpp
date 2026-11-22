#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <vector>

#include "core/game.hpp"

// A candidate move and its score for the player to move (higher is better).
struct MoveScore {
    Position pos;
    int score;
};
using MoveScores = std::vector<MoveScore>;

// Shared by a running search and the interface: the search publishes how far it got, the interface
// reads it every frame (debug view) and asks the search to stop when its position is no longer needed.
struct SearchProgress {
    std::atomic<int> depth{0};        // depth being searched
    std::atomic<long long> nodes{0};  // positions evaluated so far
    std::atomic<int> bestIndex{-1};   // Position::index() of the best move found so far, -1 if none
    std::atomic<int> bestScore{0};    // its score (read without a lock: may lag one move behind bestIndex)
    std::atomic<bool> stop{false};    // set by the interface; the search returns as soon as it sees it

    void publishBest(Position pos, int score) {
        bestScore = score;
        bestIndex = pos.index();
    }
};

// Scores every legal move of a position, best first.
// Placeholder one-ply heuristic: the minimax engine (branch mainhi) will replace scoreMoves(),
// return the same kind of list and fill `progress` as it goes.
class AiEngine {
public:
    MoveScores scoreMoves(const Board& board, Player player, SearchProgress& progress) const;
};

// The move the AI plays: the highest score. nullopt when there is no legal move.
std::optional<Position> bestMove(const MoveScores& scores);

// Swap / Swap2: the color the AI takes, from the scores (best first) of the player to move. It takes
// that player's color when its best move scores at least 0 (that side is at least even), the other
// color otherwise. It never asks for two more stones.
ColorChoice pickColor(const MoveScores& scores, Player toMove);

// The `count` best moves, best first.
MoveScores topMoves(const MoveScores& scores, std::size_t count);

// The moves the coach suggests, best first: those within SUGGESTION_MARGIN_PERCENT of the best score
// (measured on |best|, so it works whatever the engine's scale), at most SUGGESTION_MAX.
inline constexpr int SUGGESTION_MARGIN_PERCENT = 10;
inline constexpr std::size_t SUGGESTION_MAX = 5;
MoveScores selectSuggestions(const MoveScores& scores);
