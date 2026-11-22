#pragma once

#include <chrono>
#include <vector>

#include "ai/ai_engine.hpp"
#include "ai/move_generator.hpp"
#include "ai/search_board.hpp"
#include "ai/transposition_table.hpp"

// Minimax search of one position, in its negamax form: a position is always scored for the player
// to move, and what is good for one player is exactly as bad for the other, so
//     score(position) = max over the moves of  -score(position after the move).
// Alpha-beta pruning skips the moves that cannot change the result: once a move is known to be
// worse than one already found elsewhere, its remaining answers are not searched.
//
// Iterative deepening: the position is searched 1 move ahead, then 2, then 3... Each pass is much
// longer than the previous ones together, so the earlier passes cost little, and they give the
// next one the best move to try first. It also means there is always a complete answer to return
// when time runs out.
class Search {
public:
    // A won position, minus the number of moves to get there: the AI prefers the fastest win
    // and the slowest defeat.
    static constexpr int WIN = 1'000'000;

    Search(const Board& board, Player toMove, SearchProgress& progress, TranspositionTable& table);

    // Moves looked at in each position: more near the root, where a mistake costs the most.
    // The root also considers cells two away from a stone; deeper, only those next to one.
    static constexpr int ROOT_WIDTH = 16;
    static constexpr int widthAt(int ply) { return ply <= 2 ? 10 : 5; }

    // The best legal moves, best first, searched as deep as `limits` allow.
    MoveScores run(SearchLimits limits);

    // The same at one fixed depth, without time limit.
    MoveScores scoreMoves(int depth);

    // After a search: the moves it expects both players to play, starting with its best move.
    // Read back from the transposition table, which holds the best move of each position.
    std::vector<Position> expectedLine();

private:
    const Board& m_rootBoard;  // for the legality of the root moves (double-three)
    const Player m_player;
    SearchBoard m_board;
    SearchProgress& m_progress;
    TranspositionTable& m_table;
    std::vector<RatedMove> m_rootMoves;  // best first, reordered after each pass
    std::chrono::steady_clock::time_point m_deadline = std::chrono::steady_clock::time_point::max();
    bool m_aborted = false;  // out of time or asked to stop: the current pass is dropped
    int m_depth = 0;         // depth of the last complete pass

    bool searchRoot(int depth);
    MoveScores rootScores() const;
    bool outOfTime();

    MoveList legalRootMoves() const;
    int negamax(int depth, int ply, int alpha, int beta, int color);
};
