#pragma once

#include <optional>
#include <string>
#include <vector>

#include "ai/ai_engine.hpp"
#include "app/ai_stats.hpp"
#include "app/game_config.hpp"
#include "ui/view_state.hpp"

// Everything drawn in one frame. Built by buildUIState(); the renderers only read it.
struct UIState {
    enum class OverlayKind { LAST_MOVE, FORBIDDEN, THREAT, SUGGESTION };

    struct Overlay {
        Position pos;
        OverlayKind kind;
    };

    struct Stone {
        Position pos;
        Player player;
        int moveNumber;
    };

    struct CellInfo {
        std::string coord;
        bool isLegal = true;
        std::string legality;  // "Legal" or "Illegal: <reason>"
        std::optional<int> score;
    };

    struct HistoryRow {
        int number;
        std::string time;
        std::string player;
        std::string color;
        std::string coord;
        std::string event;
    };

    // Board
    std::vector<Stone> stones;
    bool showMoveNumbers = false;
    std::vector<Overlay> overlays;
    std::optional<Position> hoverPos;
    Player currentPlayer = Player::BLACK;
    MoveScores heatMap;        // debug: score of every legal move
    MoveScores topCandidates;  // debug: best moves, ranked

    // Side panel
    std::string turnLabel;
    bool isGameOver = false;
    GameConfig config;
    bool coachEnabled = false;
    bool debugEnabled = false;
    int blackCaptures = 0;
    int whiteCaptures = 0;
    std::optional<AiStats> aiStats;  // HUMAN_VS_AI only, after the first AI move
    std::optional<std::string> warning;
    std::optional<CellInfo> hoveredCell;

    // Popups
    Popup popup = Popup::NONE;
    std::string popupMessage;
    std::vector<HistoryRow> history;
    int historyScroll = 0;
};
