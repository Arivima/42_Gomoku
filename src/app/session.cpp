#include "app/session.hpp"

#include <chrono>

void Session::start(const GameConfig& config) {
    m_config = config;
    m_game = Game{};
    m_aiStats = AiStatsAccumulator{};
    m_analysis.reset();
}

std::optional<MoveResult> Session::playHuman(Position pos) {
    if (isAiTurn()) return std::nullopt;
    return play(pos);
}

std::optional<MoveResult> Session::playAi() {
    if (!isAiTurn()) return std::nullopt;

    const auto start = std::chrono::steady_clock::now();
    const MoveScores scores = m_ai.scoreMoves(m_game.getBoard(), m_game.getCurrentPlayer());
    const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();

    const std::optional<Position> move = bestMove(scores);
    if (!move) return std::nullopt;
    m_aiStats.record(ms, m_ai.searchDepth());
    return play(*move);
}

void Session::undo() {
    while (m_game.undoMove()) {
        if (!isHumanVsAi() || m_game.getCurrentPlayer() == m_config.humanColor) break;
    }
    m_analysis.reset();
}

void Session::redo() {
    while (m_game.redoMove()) {
        if (!isHumanVsAi() || m_game.isGameOver() || m_game.getCurrentPlayer() == m_config.humanColor) break;
    }
    m_analysis.reset();
}

bool Session::isAiTurn() const {
    return isHumanVsAi() && !m_game.isGameOver() && m_game.getCurrentPlayer() != m_config.humanColor;
}

const MoveScores& Session::getAnalysis() const {
    if (!m_analysis) m_analysis = m_ai.scoreMoves(m_game.getBoard(), m_game.getCurrentPlayer());
    return *m_analysis;
}

MoveResult Session::play(Position pos) {
    const MoveResult result = m_game.makeMove(pos);
    if (result.success()) m_analysis.reset();
    return result;
}
