#include "ai/ai_engine.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "core/rules.hpp"

namespace {

constexpr int WEIGHT_ATTACK = 10;
constexpr int WEIGHT_DEFENSE = 14;  // slightly above attack to favour blocking
constexpr float WEIGHT_CENTER = 1.5f;

bool byScoreDesc(const MoveScore& a, const MoveScore& b) { return a.score > b.score; }

// `cell` stones directly aligned with `pos` along both senses of `d` (pos itself excluded).
int countAligned(const Board& board, Position pos, Direction d, Cell cell) {
    int count = 0;
    for (int sense : {1, -1})
        for (int step = 1; step < Gomoku::WIN_LENGTH && board.getCell(pos.moved(d, sense * step)) == cell; ++step)
            ++count;
    return count;
}

// Quadratic in the number of aligned stones, for both attack and defense, plus a small centre bonus.
int scoreCell(const Board& board, Position pos, Player player) {
    int score = 0;
    for (Direction d : DIRECTIONS) {
        const int own = countAligned(board, pos, d, playerToCell(player));
        const int opp = countAligned(board, pos, d, playerToCell(opponent(player)));
        score += own * own * WEIGHT_ATTACK + opp * opp * WEIGHT_DEFENSE;
    }
    constexpr float center = (Gomoku::BOARD_SIZE - 1) / 2.f;
    const float distance = std::hypot(pos.x - center, pos.y - center);
    return score + static_cast<int>(std::max(0.f, center - distance) * WEIGHT_CENTER);
}

}  // namespace

MoveScores AiEngine::scoreMoves(const Board& board, Player player, SearchProgress& progress) const {
    progress.depth = 1;
    MoveScores scores;
    for (Position pos : ALL_POSITIONS) {
        if (progress.stop) break;
        if (Rules::checkMove(board, pos, player) != MoveFailReason::NONE) continue;
        const int score = scoreCell(board, pos, player);
        scores.push_back({pos, score});
        ++progress.nodes;
        if (scores.size() == 1 || score > progress.bestScore) progress.publishBest(pos, score);
    }
    std::stable_sort(scores.begin(), scores.end(), byScoreDesc);
    return scores;
}

std::optional<Position> bestMove(const MoveScores& scores) {
    if (scores.empty()) return std::nullopt;
    return std::max_element(scores.begin(), scores.end(),
                            [](const MoveScore& a, const MoveScore& b) { return a.score < b.score; })
        ->pos;
}

ColorChoice pickColor(const MoveScores& scores, Player toMove) {
    const bool takeToMove = scores.empty() || scores.front().score >= 0;
    const Player taken = takeToMove ? toMove : opponent(toMove);
    return taken == Player::BLACK ? ColorChoice::BLACK : ColorChoice::WHITE;
}

MoveScores topMoves(const MoveScores& scores, std::size_t count) {
    MoveScores best = scores;
    const std::size_t kept = std::min(count, best.size());
    std::partial_sort(best.begin(), best.begin() + static_cast<std::ptrdiff_t>(kept), best.end(), byScoreDesc);
    best.resize(kept);
    return best;
}

MoveScores selectSuggestions(const MoveScores& scores) {
    MoveScores suggestions = topMoves(scores, SUGGESTION_MAX);
    if (suggestions.empty()) return suggestions;
    const long long best = suggestions.front().score;
    const long long margin = std::abs(best) * SUGGESTION_MARGIN_PERCENT / 100;
    const auto tooFar = [&](const MoveScore& move) { return best - move.score > margin; };
    suggestions.erase(std::find_if(suggestions.begin(), suggestions.end(), tooFar), suggestions.end());
    return suggestions;
}
