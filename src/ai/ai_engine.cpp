#include "ai/ai_engine.hpp"

#include <algorithm>
#include <cstdlib>

#include "ai/search.hpp"

AiEngine::AiEngine(SearchLimits limits) : m_limits(limits), m_table(std::make_shared<TranspositionTable>()) {}

SearchOutcome AiEngine::search(const Board& board, Player player, SearchProgress& progress) const {
    Search search(board, player, progress, *m_table);
    MoveScores scores = search.run(m_limits);
    return {std::move(scores), search.expectedLine()};
}

std::optional<Position> bestMove(const MoveScores& scores) {
    return scores.empty() ? std::nullopt : std::optional<Position>(scores.front().pos);
}

ColorChoice pickColor(const MoveScores& scores, Player toMove) {
    const bool takeToMove = scores.empty() || scores.front().score >= 0;
    const Player taken = takeToMove ? toMove : opponent(toMove);
    return taken == Player::BLACK ? ColorChoice::BLACK : ColorChoice::WHITE;
}

MoveScores topMoves(const MoveScores& scores, std::size_t count) {
    return MoveScores(scores.begin(), scores.begin() + static_cast<std::ptrdiff_t>(std::min(count, scores.size())));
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
