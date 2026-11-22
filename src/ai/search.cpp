#include "ai/search.hpp"

#include <algorithm>

#include "core/rules.hpp"

Search::Search(const Board& board, Player toMove, SearchProgress& progress)
    : m_rootBoard(board), m_player(toMove), m_board(board), m_progress(progress) {}

MoveScores Search::scoreMoves(int depth) {
    if (m_rootBoard.getStoneCount() == 0) return {{Rules::BOARD_CENTER, 0}};
    const int color = SearchBoard::colorOf(m_player);
    m_progress.depth = depth;

    MoveScores scores;
    for (Position pos : ALL_POSITIONS) {
        const int index = SearchBoard::indexOf(pos);
        if (!m_board.isCandidate(index) || Rules::checkMove(m_rootBoard, pos, m_player) != MoveFailReason::NONE)
            continue;
        const SearchBoard::Move move = m_board.place(index, color);
        const int score = -negamax(depth - 1, 1, -WIN, WIN, SearchBoard::opponentOf(color));
        m_board.undo(move);
        if (scores.empty() || score > m_progress.bestScore) m_progress.publishBest(pos, score);
        scores.push_back({pos, score});
    }
    std::stable_sort(scores.begin(), scores.end(),
                     [](const MoveScore& a, const MoveScore& b) { return a.score > b.score; });
    return scores;
}

// Score of the position for `color`, who is to move, searching `depth` more moves.
// `ply` is the number of moves played since the root.
int Search::negamax(int depth, int ply, int alpha, int beta, int color) {
    ++m_progress.nodes;
    const int opponent = SearchBoard::opponentOf(color);

    // The game may be over (the opponent played last).
    if (m_board.captures(opponent) >= Gomoku::CAPTURE_WIN) return ply - WIN;
    if (m_board.hasFive(color)) return WIN - ply;  // my five survived the opponent's answer
    // Endgame capture: the opponent just aligned five, only a capture can save me.
    const bool mustCapture = m_board.hasFive(opponent);

    if (depth <= 0 && !mustCapture) {
        if (m_board.fours(color) > 0) return WIN - ply - 1;  // I complete a five next move
        return m_board.evaluate(color);
    }

    int best = ply - WIN;  // no saving capture: lost
    bool moved = false;
    for (int index = 0; index < SearchBoard::CELL_COUNT; ++index) {
        if (!m_board.isCandidate(index)) continue;
        if (mustCapture && m_board.countCapturedPairs(index, color) == 0) continue;
        moved = true;
        const SearchBoard::Move move = m_board.place(index, color);
        const int score = -negamax(depth - 1, ply + 1, -beta, -alpha, opponent);
        m_board.undo(move);
        best = std::max(best, score);
        alpha = std::max(alpha, score);
        if (alpha >= beta) break;  // the opponent already has a better option elsewhere
    }
    if (!moved && !mustCapture) return 0;  // nowhere to play: draw
    return best;
}
