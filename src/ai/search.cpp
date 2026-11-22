#include "ai/search.hpp"

#include <algorithm>
#include <cstdlib>

#include "core/rules.hpp"

Search::Search(const Board& board, Player toMove, SearchProgress& progress, TranspositionTable& table)
    : m_rootBoard(board), m_player(toMove), m_board(board), m_progress(progress), m_table(table) {}

namespace {

using Clock = std::chrono::steady_clock;

constexpr int NODES_BETWEEN_CLOCK_CHECKS = 1024;
constexpr int DECIDED = Search::WIN - 1000;  // beyond this, a win or a loss has been found

// Root moves this close to the best one get an exact score, the others only an upper bound:
// enough for the coach's suggestions, and much cheaper than scoring every move exactly.
int exactMargin(int best) { return std::abs(best) / 8 + 30; }

// A win is scored by its distance from the root, but the table is shared by positions met at
// different distances: wins are stored by their distance from the position itself.
int toTable(int score, int ply) { return score > DECIDED ? score + ply : score < -DECIDED ? score - ply : score; }
int fromTable(int score, int ply) { return score > DECIDED ? score - ply : score < -DECIDED ? score + ply : score; }

}  // namespace

MoveScores Search::run(SearchLimits limits) {
    const Clock::time_point start = Clock::now();
    m_deadline = start + std::chrono::milliseconds(limits.timeMs);
    MoveScores scores = scoreMoves(1);
    int completed = 1;
    for (int depth = 2; depth <= limits.maxDepth && !m_aborted; ++depth) {
        const bool forced = scores.size() <= 1;
        const bool decided = !scores.empty() && std::abs(scores.front().score) >= DECIDED;
        const bool noTimeForMore = Clock::now() - start > std::chrono::milliseconds(limits.timeMs) / 2;
        if (forced || decided || noTimeForMore) break;
        m_progress.depth = depth;
        if (!searchRoot(depth)) break;  // out of time: keep the previous pass
        scores = rootScores();
        completed = depth;
        m_progress.publishBest(scores.front().pos, scores.front().score);
    }
    m_progress.depth = m_depth = completed;  // the depth of the answer, not of an interrupted pass
    return scores;
}

MoveScores Search::scoreMoves(int depth) {
    if (m_rootBoard.getStoneCount() == 0) return {{Rules::BOARD_CENTER, 0}};
    const MoveList moves = legalRootMoves();
    m_rootMoves.assign(moves.begin(), moves.end());
    m_progress.depth = m_depth = depth;
    searchRoot(depth);
    const MoveScores scores = rootScores();
    if (!scores.empty()) m_progress.publishBest(scores.front().pos, scores.front().score);
    return scores;
}

// One pass over the root moves at `depth`; false if it was interrupted (scores left untouched).
bool Search::searchRoot(int depth) {
    const int color = SearchBoard::colorOf(m_player);
    std::vector<RatedMove> searched = m_rootMoves;
    int best = -WIN;
    for (RatedMove& candidate : searched) {
        const int alpha = (best == -WIN) ? -WIN : best - exactMargin(best);
        const SearchBoard::Move move = m_board.place(candidate.index, color);
        candidate.score = -negamax(depth - 1, 1, -WIN, -alpha, SearchBoard::opponentOf(color));
        m_board.undo(move);
        if (m_aborted) return false;
        best = std::max(best, candidate.score);
    }
    std::stable_sort(searched.begin(), searched.end(),
                     [](const RatedMove& a, const RatedMove& b) { return a.score > b.score; });
    m_rootMoves = std::move(searched);
    return true;
}

std::vector<Position> Search::expectedLine() {
    if (m_rootMoves.empty())
        return m_rootBoard.getStoneCount() == 0 ? std::vector{Rules::BOARD_CENTER} : std::vector<Position>{};
    std::vector<Position> line;
    std::vector<SearchBoard::Move> played;
    int color = SearchBoard::colorOf(m_player);
    int index = m_rootMoves.front().index;
    while (index >= 0 && m_board.at(index) == SearchBoard::EMPTY && static_cast<int>(line.size()) < m_depth) {
        line.push_back(SearchBoard::positionOf(index));
        played.push_back(m_board.place(index, color));
        color = SearchBoard::opponentOf(color);
        const TranspositionTable::Entry* entry = m_table.find(m_board.hash(color));
        index = entry ? entry->move : -1;
    }
    for (auto move = played.rbegin(); move != played.rend(); ++move) m_board.undo(*move);
    return line;
}

MoveScores Search::rootScores() const {
    MoveScores scores;
    for (const RatedMove& move : m_rootMoves) scores.push_back({SearchBoard::positionOf(move.index), move.score});
    return scores;
}

// Checked every few nodes only: reading the clock is slow compared to a node.
bool Search::outOfTime() {
    if (m_progress.nodes % NODES_BETWEEN_CLOCK_CHECKS == 0 && (m_progress.stop || Clock::now() > m_deadline))
        m_aborted = true;
    return m_aborted;
}

// The moves generated for the root that the rules accept: the search itself ignores double-threes,
// but the move actually played must be legal. If none of the best ones is, every candidate is tried.
MoveList Search::legalRootMoves() const {
    const int color = SearchBoard::colorOf(m_player);
    MoveList moves;
    for (int width : {ROOT_WIDTH, Gomoku::CELL_COUNT}) {
        generateMoves(m_board, color, width, false, m_board.hasFive(SearchBoard::opponentOf(color)), moves);
        const auto illegal = [&](const RatedMove& move) {
            return Rules::checkMove(m_rootBoard, SearchBoard::positionOf(move.index), m_player) != MoveFailReason::NONE;
        };
        moves.count = static_cast<int>(std::remove_if(moves.moves.begin(), moves.moves.begin() + moves.count, illegal) -
                                       moves.moves.begin());
        if (moves.count > 0) break;
    }
    return moves;
}

// Score of the position for `color`, who is to move, searching `depth` more moves.
// `ply` is the number of moves played since the root.
int Search::negamax(int depth, int ply, int alpha, int beta, int color) {
    if (outOfTime()) return 0;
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

    // Already searched at least this deep? Reuse the result, or at least its best move.
    const std::uint64_t key = m_board.hash(color);
    int knownBest = -1;
    if (const TranspositionTable::Entry* entry = m_table.find(key)) {
        knownBest = entry->move;
        const int score = fromTable(entry->score, ply);
        if (entry->depth >= depth && (entry->bound == TranspositionTable::EXACT ||
                                      (entry->bound == TranspositionTable::LOWER && score >= beta) ||
                                      (entry->bound == TranspositionTable::UPPER && score <= alpha)))
            return score;
    }

    MoveList moves;
    generateMoves(m_board, color, widthAt(ply), true, mustCapture, moves);
    if (moves.count == 0) return mustCapture ? ply - WIN : 0;  // no saving capture: lost; nowhere to play: draw
    if (RatedMove* known = std::find_if(moves.moves.begin(), moves.moves.begin() + moves.count,
                                        [&](const RatedMove& m) { return m.index == knownBest; });
        known != moves.moves.begin() + moves.count)
        std::rotate(moves.moves.begin(), known, known + 1);  // the known best move first

    const int alphaAtStart = alpha;
    int best = -WIN, bestMove = -1;
    for (const RatedMove& candidate : moves) {
        const SearchBoard::Move move = m_board.place(candidate.index, color);
        const int score = -negamax(depth - 1, ply + 1, -beta, -alpha, opponent);
        m_board.undo(move);
        if (m_aborted) return 0;
        if (score > best) best = score, bestMove = candidate.index;
        alpha = std::max(alpha, score);
        if (alpha >= beta) break;  // the opponent already has a better option elsewhere
    }
    const TranspositionTable::Bound bound = best <= alphaAtStart ? TranspositionTable::UPPER
                                            : best >= beta       ? TranspositionTable::LOWER
                                                                 : TranspositionTable::EXACT;
    m_table.store(key, std::max(depth, 0), toTable(best, ply), bound, bestMove);
    return best;
}
