#pragma once

#include <optional>

#include "ai/ai_engine.hpp"
#include "app/ai_stats.hpp"
#include "app/game_config.hpp"
#include "core/game.hpp"

// One game as the players experience it: who is human and who is the AI, the AI turns,
// and undo/redo that skip over the AI's moves. Independent of SFML.
class Session {
public:
    void start(const GameConfig& config);

    // nullopt when it is not a human's turn.
    std::optional<MoveResult> playHuman(Position pos);
    // nullopt when it is not the AI's turn (or the AI has no legal move).
    std::optional<MoveResult> playAi();

    // Against the AI, undo goes back to the human's previous turn and redo to the next one.
    void undo();
    void redo();

    bool isAiTurn() const;
    const Game& getGame() const { return m_game; }
    const GameConfig& getConfig() const { return m_config; }
    std::optional<AiStats> getAiStats() const { return m_aiStats.summary(); }

    // Scores of every legal move for the player to move, computed once per position.
    const MoveScores& getAnalysis() const;

private:
    GameConfig m_config;
    Game m_game;
    AiEngine m_ai;
    AiStatsAccumulator m_aiStats;
    mutable std::optional<MoveScores> m_analysis;  // cache, cleared whenever the position changes

    MoveResult play(Position pos);
    bool isHumanVsAi() const { return m_config.mode == GameMode::HUMAN_VS_AI; }
};
