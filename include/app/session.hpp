#pragma once

#include <chrono>
#include <future>
#include <memory>
#include <optional>

#include "ai/ai_engine.hpp"
#include "app/ai_stats.hpp"
#include "app/game_config.hpp"
#include "core/game.hpp"

// One game as the players experience it: who is human and who is the AI, the AI turns,
// and undo/redo that skip over the AI's moves. Independent of SFML.
//
// The AI search runs in a background thread so the window stays responsive. The same search
// serves the AI's move and the coach/debug views: one search per position, at most one at a time.
class Session {
public:
    // One finished AI search: the scored moves, how long it took, how deep it went, how many positions it evaluated.
    struct SearchResult {
        MoveScores scores;
        float ms = 0.f;
        int depth = 0;
        long long nodes = 0;
        std::vector<Position> line;    // the moves the search expects, starting with its best one
        Player player = Player::NONE;  // who was to move
    };

    // Snapshot of the search running on the current position (debug view, refreshed every frame).
    struct LiveSearch {
        float ms;
        int depth;
        long long nodes;
        std::optional<MoveScore> best;  // best move found so far
    };

    // The search behind a move that was played: the AI's own for its moves, the coach's analysis
    // for a human's when there was one.
    struct MoveSearch {
        float ms;
        int depth;
        long long nodes;
    };

    // Board hints of the current position, computed once per position.
    struct PositionHints {
        std::vector<Position> forbidden;        // double-threes for the player to move (coach)
        std::vector<Position> threats;          // (coach)
        std::vector<Position> endgameCaptures;  // captures that answer a pending five
    };

    explicit Session(SearchLimits limits = {}) : m_ai(limits) {}
    ~Session();  // stops the running search instead of waiting for it

    void start(const GameConfig& config);

    // nullopt when it is not a human's turn.
    std::optional<MoveResult> playHuman(Position pos);

    // Swap / Swap2: a human's answer to the color choice. False when it is not theirs to make.
    bool chooseColor(ColorChoice choice);

    // Against the AI, undo goes back to the human's previous turn and redo to the next one.
    void undo();
    void redo();

    // Call every frame. Collects the finished search, starts the one the position needs (on the
    // AI's turn, or for the coach/debug views when `wantAnalysis`), and plays the AI move (or makes
    // its color choice) once its search is done, if `aiMayPlay`. Returns the result of that move.
    std::optional<MoveResult> update(bool wantAnalysis, bool aiMayPlay = true);

    // True while update() still has something to do: a search to start, or one running.
    bool hasPendingWork(bool wantAnalysis) const { return isSearching() || needsSearch(wantAnalysis); }

    bool isAiTurn() const;  // the AI must move or choose a color
    bool isAiSeat(Seat seat) const;
    bool isSearching() const { return m_search.valid(); }
    const Game& getGame() const { return m_game; }
    const GameConfig& getConfig() const { return m_config; }
    std::optional<AiStats> getAiStats() const;  // nullopt until the AI has played
    // The search behind move `moveIndex` (0-based) of the history, if any.
    const MoveSearch* getMoveSearch(int moveIndex) const;

    // Search of the current position (every legal move scored); nullptr until it is done.
    const SearchResult* getAnalysis() const { return m_analysis ? &m_analysis->result : nullptr; }

    // Progress of the search of the current position while it runs.
    std::optional<LiveSearch> getLiveSearch() const;

    const PositionHints& getHints() const { return m_hints; }

    // The search the AI played its last move from (debug view); nullptr before its first move.
    const SearchResult* getLastAiSearch() const { return m_lastAiSearch ? &*m_lastAiSearch : nullptr; }

private:
    using Clock = std::chrono::steady_clock;

    struct Search {
        int positionVersion;
        SearchResult result;
    };

    GameConfig m_config;
    Game m_game;
    AiEngine m_ai;
    std::vector<std::optional<MoveSearch>> m_moveSearches;  // by move index; kept for redo
    int m_positionVersion = 0;                              // bumped whenever the position changes
    std::future<Search> m_search;                           // running search, if any
    std::shared_ptr<SearchProgress> m_progress;             // its progress, shared with the search thread
    int m_searchVersion = 0;                                // position it searches
    Clock::time_point m_searchStart;
    std::optional<Search> m_analysis;  // finished search of the current position
    std::optional<SearchResult> m_lastAiSearch;
    PositionHints m_hints;

    MoveResult play(Position pos);
    template <typename Step>
    void stepThroughHistory(Step step);
    void onPositionChanged();
    void collectSearch();
    void startSearch();
    bool needsSearch(bool wantAnalysis) const;
};
