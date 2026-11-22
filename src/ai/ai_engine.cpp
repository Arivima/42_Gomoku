#include "ai/ai_engine.hpp"

#include <algorithm>
#include <cstdlib>

#include "ai/search.hpp"

namespace {

bool byScoreDesc(const MoveScore& a, const MoveScore& b) { return a.score > b.score; }

}  // namespace

AiEngine::AiEngine(SearchLimits limits) : m_limits(limits), m_table(std::make_shared<TranspositionTable>()) {}

MoveScores AiEngine::scoreMoves(const Board& board, Player player, SearchProgress& progress) const {
    return Search(board, player, progress, *m_table).run(m_limits);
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
