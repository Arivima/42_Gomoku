#pragma once

#include <optional>
#include <string>
#include <vector>

#include "ai/ai_engine.hpp"
#include "app/ai_stats.hpp"
#include "app/game_config.hpp"

class Session;

enum class Popup { NONE, ILLEGAL_MOVE, ENDGAME_CAPTURE, GAME_OVER, RULES, HISTORY };

// Interface-only state owned by the app (toggles, hover, open popup). Not part of the game.
struct ViewState {
    bool coachEnabled = false;
    bool debugEnabled = false;
    bool paused = false;  // AI_VS_AI only: the AIs wait
    std::optional<Position> hoverPos;
    Popup popup = Popup::NONE;
    std::string popupMessage;
    int historyScroll = 0;
};

// Everything drawn in one frame. Built by buildUIState(); the renderers only read it.
struct UIState {
    struct Stone {
        Position pos;
        Player player;
        int moveNumber;
    };

    // A move the AI scored: its rank in the search (1 = best) and what its score means.
    struct RankedMove {
        Position pos;
        int rank;
        std::string meaning;  // "gagne en 3 coups", "avantage de 120"
    };

    struct CellInfo {
        std::string coord;
        bool isLegal = true;
        std::string legality;    // "coup autorisé" or the refusal reason
        std::string evaluation;  // debug only: what the AI thinks of the move, empty if it did not study it
    };

    struct SearchInfo {
        float ms;
        int depth;
        long long nodes;  // positions evaluated
    };

    struct LiveSearchInfo {
        SearchInfo search;      // so far
        std::string bestCoord;  // best move found so far, empty if none yet
        int bestScore = 0;
    };

    struct ColorChoiceInfo {
        std::string chooser;               // "Joueur 2"
        std::vector<std::string> options;  // button labels, in Game::getChoiceOptions() order
    };

    struct HistoryRow {
        int number;
        std::string time;
        std::string player;
        std::string color;
        std::string coord;
        std::string searchTime, searchDepth, searchNodes;  // the search behind the move, empty if none
        std::string event;
    };

    // Board
    std::vector<Stone> stones;
    bool showMoveNumbers = false;
    std::optional<Position> hoverPos;  // empty cell under the mouse
    bool showGhost = false;            // a human is to play: preview their stone at hoverPos
    Player currentPlayer = Player::BLACK;
    // Facts of the game, always shown.
    std::optional<Position> lastMove;
    std::vector<Position> capturedStones;  // by the last move
    std::vector<Position> winLine;         // the winning alignment
    std::vector<Position> pendingLine;     // a five that can still be broken (endgame capture)
    bool showProZone = false;              // Pro opening, Black's second stone: the square it must stay out of
    // Coach: what the player to move should know.
    std::vector<Position> forbidden;       // double-threes
    std::vector<Position> threats;         // opponent stones about to win
    std::vector<Position> captureRisks;    // cells where the opponent would capture a pair
    std::vector<Position> savingCaptures;  // captures that answer the pending five
    std::vector<RankedMove> suggestions;   // the best moves of the search of this position
    // Debug: what the AI looked at.
    std::vector<RankedMove> studiedMoves;  // every move of the search (one may have been played since)
    std::vector<Stone> expectedLine;       // the moves it expects from both players, numbered from 1

    // Side panel
    std::string turnLabel;   // who is to act, or the outcome
    std::string turnNumber;  // "Tour 12"
    bool isGameOver = false;
    GameConfig config;
    std::string players;  // who plays Black / White
    bool coachEnabled = false;
    bool debugEnabled = false;
    int blackCaptures = 0;
    int whiteCaptures = 0;
    std::optional<AiStats> aiStats;              // with an AI, after its first move
    std::optional<SearchInfo> suggestionSearch;  // HUMAN_VS_HUMAN, coach on, once the search is done
    std::optional<SearchInfo> debugSearch;       // debug on: the search behind the studied moves
    std::optional<LiveSearchInfo> liveSearch;    // debug on: the search running on the current position
    std::optional<std::string> openingHint;      // what the opening rule expects now
    std::optional<std::string> warning;
    std::optional<CellInfo> hoveredCell;

    // Popups
    std::optional<ColorChoiceInfo> colorChoice;  // Swap / Swap2: a human must choose a color (modal)
    Popup popup = Popup::NONE;
    std::string popupMessage;
    std::vector<HistoryRow> history;
    int historyScroll = 0;
};

// Snapshot of the session and the interface state for the renderers.
UIState buildUIState(const Session& session, const ViewState& view);
