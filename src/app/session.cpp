#include "app/session.hpp"

#include <algorithm>

Session::~Session() {
    if (m_progress) m_progress->stop = true;
}

void Session::start(const GameConfig& config) {
    m_config = config;
    m_game = Game{Board{}, Player::BLACK, config.openingRule};
    m_moveSearches.clear();
    m_lastAiSearch.reset();
    onPositionChanged();
}

std::optional<MoveResult> Session::playHuman(Position pos) {
    if (isAiTurn()) return std::nullopt;
    return play(pos);
}

bool Session::chooseColor(ColorChoice choice) { return !isAiTurn() && m_game.choose(choice); }

void Session::undo() {
    stepThroughHistory([&] { return m_game.undoMove(); });
}

void Session::redo() {
    stepThroughHistory([&] { return m_game.redoMove(); });
}

// Undoes or redoes one step; against the AI, as many as it takes to be back on the human's turn.
// Nothing to undo or redo: the position, its search and its hints are left alone.
template <typename Step>
void Session::stepThroughHistory(Step step) {
    bool moved = false;
    while (step()) {
        moved = true;
        if (m_config.mode != GameMode::HUMAN_VS_AI || !isAiTurn()) break;
    }
    if (!moved) return;
    m_lastAiSearch.reset();
    onPositionChanged();
}

std::optional<MoveResult> Session::update(bool wantAnalysis, bool aiMayPlay) {
    collectSearch();
    if (needsSearch(wantAnalysis) && !isSearching()) startSearch();
    if (!aiMayPlay || !isAiTurn() || !m_analysis) return std::nullopt;

    const SearchResult& search = m_analysis->result;
    if (m_game.getChooser()) {
        m_game.choose(pickColor(search.scores, m_game.getCurrentPlayer()));
        return std::nullopt;
    }
    // Nothing the game accepts among the engine's candidates: play the legal move nearest the centre.
    std::optional<Position> move = bestMove(search.scores);
    if (!move) move = m_game.findLegalMoveNear(Rules::BOARD_CENTER);
    if (!move) return std::nullopt;
    m_lastAiSearch = search;
    return play(*move);
}

bool Session::needsSearch(bool wantAnalysis) const {
    return !m_analysis && (isAiTurn() || (wantAnalysis && !m_game.isGameOver()));
}

bool Session::isAiTurn() const { return !m_game.isGameOver() && isAiSeat(m_game.getSeatToAct()); }

bool Session::isAiSeat(Seat seat) const {
    if (m_config.mode == GameMode::HUMAN_VS_HUMAN) return false;
    return m_config.mode == GameMode::AI_VS_AI || seat != m_config.humanSeat;
}

const Session::MoveSearch* Session::getMoveSearch(int moveIndex) const {
    const bool known = moveIndex < m_game.getMoveCount() && moveIndex < static_cast<int>(m_moveSearches.size());
    return known && m_moveSearches[moveIndex] ? &*m_moveSearches[moveIndex] : nullptr;
}

// From the searches behind the AI's moves still in the history (an undone move no longer counts).
std::optional<AiStats> Session::getAiStats() const {
    AiStats stats;
    float totalMs = 0.f;
    int totalDepth = 0, count = 0;
    const auto& moves = m_game.getMoveHistory();
    for (int i = 0; i < static_cast<int>(moves.size()); ++i) {
        const MoveSearch* search = getMoveSearch(i);
        if (!search || !isAiSeat(m_game.seatOf(i, moves[i].player))) continue;
        stats.lastMs = search->ms, stats.lastDepth = search->depth;
        stats.minMs = count ? std::min(stats.minMs, search->ms) : search->ms;
        stats.maxMs = std::max(stats.maxMs, search->ms);
        stats.minDepth = count ? std::min(stats.minDepth, search->depth) : search->depth;
        stats.maxDepth = std::max(stats.maxDepth, search->depth);
        totalMs += search->ms, totalDepth += search->depth, ++count;
    }
    if (count == 0) return std::nullopt;
    stats.avgMs = totalMs / static_cast<float>(count);
    stats.avgDepth = totalDepth / count;
    return stats;
}

MoveResult Session::play(Position pos) {
    // The search of the position this move is played from, if one finished.
    std::optional<MoveSearch> search;
    if (m_analysis) search = MoveSearch{m_analysis->result.ms, m_analysis->result.depth, m_analysis->result.nodes};
    const int moveIndex = m_game.getMoveCount();
    const MoveResult result = m_game.makeMove(pos);
    if (result.success()) {
        m_moveSearches.resize(moveIndex);  // a new move replaces whatever could have been redone
        m_moveSearches.push_back(search);
        onPositionChanged();
    }
    return result;
}

// A search still running for the old position is told to stop; its result is dropped when collected.
void Session::onPositionChanged() {
    ++m_positionVersion;
    m_analysis.reset();
    if (m_progress) m_progress->stop = true;

    m_hints = {};
    if (m_game.isGameOver()) return;
    const Board& board = m_game.getBoard();
    const Player player = m_game.getCurrentPlayer();
    for (Position pos : ALL_POSITIONS)
        if (m_game.checkMoveValidity(pos) == MoveFailReason::DOUBLE_THREE) m_hints.forbidden.push_back(pos);
    m_hints.threats = Rules::findThreats(board, player);
    if (m_game.isEndgamePending()) m_hints.endgameCaptures = Rules::findEndgameCaptures(board, player);
}

void Session::collectSearch() {
    if (!m_search.valid() || m_search.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    Search search = m_search.get();
    if (search.positionVersion != m_positionVersion) return;
    // The engine only knows the board rules: the game has the last word (opening rules).
    MoveScores& scores = search.result.scores;
    const auto refused = [&](const MoveScore& move) {
        return m_game.checkMoveValidity(move.pos) != MoveFailReason::NONE;
    };
    scores.erase(std::remove_if(scores.begin(), scores.end(), refused), scores.end());
    m_analysis = std::move(search);
}

std::optional<Session::LiveSearch> Session::getLiveSearch() const {
    if (!isSearching() || m_searchVersion != m_positionVersion) return std::nullopt;
    const SearchProgress& p = *m_progress;
    std::optional<MoveScore> best;
    if (const int index = p.bestIndex; index >= 0) best = MoveScore{ALL_POSITIONS[index], p.bestScore};
    const float ms = std::chrono::duration<float, std::milli>(Clock::now() - m_searchStart).count();
    return LiveSearch{ms, p.depth, p.nodes, best};
}

// The search works on copies, so the game can change while it runs.
void Session::startSearch() {
    m_progress = std::make_shared<SearchProgress>();
    m_searchVersion = m_positionVersion;
    m_searchStart = Clock::now();
    m_search = std::async(std::launch::async, [ai = m_ai, board = m_game.getBoard(), player = m_game.getCurrentPlayer(),
                                               version = m_positionVersion, progress = m_progress] {
        const auto start = Clock::now();
        SearchOutcome found = ai.search(board, player, *progress);
        const float ms = std::chrono::duration<float, std::milli>(Clock::now() - start).count();
        return Search{version,
                      {std::move(found.scores), ms, progress->depth, progress->nodes, std::move(found.line), player}};
    });
}
