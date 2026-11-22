#pragma once

#include "ai/ai_engine.hpp"
#include "ai/move_generator.hpp"
#include "ai/search_board.hpp"

// Minimax search of one position, in its negamax form: a position is always scored for the player
// to move, and what is good for one player is exactly as bad for the other, so
//     score(position) = max over the moves of  -score(position after the move).
// Alpha-beta pruning skips the moves that cannot change the result: once a move is known to be
// worse than one already found elsewhere, its remaining answers are not searched.
class Search {
public:
    // A won position, minus the number of moves to get there: the AI prefers the fastest win
    // and the slowest defeat.
    static constexpr int WIN = 1'000'000;

    Search(const Board& board, Player toMove, SearchProgress& progress);

    // Moves looked at in each position: more near the root, where a mistake costs the most.
    static constexpr int ROOT_WIDTH = 16;
    static constexpr int widthAt(int ply) { return ply <= 2 ? 10 : 6; }

    // The best legal moves with their score `depth` moves ahead, best first.
    MoveScores scoreMoves(int depth);

private:
    const Board& m_rootBoard;  // for the legality of the root moves (double-three)
    const Player m_player;
    SearchBoard m_board;
    SearchProgress& m_progress;

    MoveList rootMoves() const;
    int negamax(int depth, int ply, int alpha, int beta, int color);
};
