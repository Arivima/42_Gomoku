#include <array>

#include "app/session.hpp"
#include "ui/labels.hpp"
#include "ui/ui_state.hpp"

namespace {

constexpr std::size_t DEBUG_CANDIDATES = 5;

// Stones on the board, each with the number of the move that placed it.
std::vector<UIState::Stone> buildStones(const Game& game) {
    std::array<int, Gomoku::CELL_COUNT> moveNumbers{};
    const auto& history = game.getMoveHistory();
    for (std::size_t i = 0; i < history.size(); ++i) moveNumbers[history[i].pos.index()] = static_cast<int>(i) + 1;

    std::vector<UIState::Stone> stones;
    for (Position pos : ALL_POSITIONS) {
        const Cell cell = game.getBoard().getCell(pos);
        if (cell != Cell::EMPTY) stones.push_back({pos, cellToPlayer(cell), moveNumbers[pos.index()]});
    }
    return stones;
}

// Always: the last move, the stones it captured and the winning line. With the coach: threats,
// forbidden cells and suggested moves.
std::vector<UIState::Overlay> buildOverlays(const Session& session, bool coachEnabled) {
    using Kind = UIState::OverlayKind;
    const Game& game = session.getGame();
    std::vector<UIState::Overlay> overlays;

    if (!game.getMoveHistory().empty()) {
        const MoveRecord& last = game.getMoveHistory().back();
        overlays.push_back({last.pos, Kind::LAST_MOVE});
        for (Position pos : last.captured) overlays.push_back({pos, Kind::CAPTURED});
    }
    if (const auto& win = game.getWinInfo(); win && !win->byCaptureWin)
        for (Position pos : win->stones) overlays.push_back({pos, Kind::WIN_LINE});
    if (const auto& pending = game.getPendingWin()) {
        for (Position pos : pending->stones) overlays.push_back({pos, Kind::ENDGAME});
        if (coachEnabled)  // where to capture is advice
            for (Position pos : session.getHints().endgameCaptures) overlays.push_back({pos, Kind::ENDGAME});
    }
    if (!coachEnabled || game.isGameOver()) return overlays;

    for (Position pos : session.getHints().threats) overlays.push_back({pos, Kind::THREAT});
    for (Position pos : session.getHints().forbidden) overlays.push_back({pos, Kind::FORBIDDEN});
    if (const Session::SearchResult* analysis = session.getAnalysis())
        for (const MoveScore& suggestion : selectSuggestions(analysis->scores))
            overlays.push_back({suggestion.pos, Kind::SUGGESTION});
    return overlays;
}

// Debug view: with an AI, the search it played its last move from (no extra search);
// between humans, the search of the current position.
const Session::SearchResult* debugSearch(const Session& session) {
    if (involvesAi(session.getConfig().mode)) return session.getLastAiSearch();
    return session.getAnalysis();
}

// Legality of the hovered cell; with the debug view, also its score in the debug search.
UIState::CellInfo buildCellInfo(const Session& session, Position pos, const Session::SearchResult* debug) {
    const MoveFailReason reason = session.getGame().checkMoveValidity(pos);
    const bool legal = (reason == MoveFailReason::NONE);

    std::optional<int> score;
    if (debug)
        for (const MoveScore& s : debug->scores)
            if (s.pos == pos) score = s.score;

    return {Labels::coord(pos), legal, legal ? "coup autorisé" : Labels::failReason(reason), score};
}

// "capture H9 H10" when the move captured, empty otherwise.
std::string captureEvent(const MoveRecord& move) {
    if (move.captured.empty()) return "";
    std::string event = "capture";
    for (Position pos : move.captured) event += " " + Labels::coord(pos);
    return event;
}

std::vector<UIState::HistoryRow> buildHistory(const Session& session) {
    const Game& game = session.getGame();
    const auto& moves = game.getMoveHistory();
    std::vector<UIState::HistoryRow> rows;
    rows.reserve(moves.size());
    for (int i = 0; i < static_cast<int>(moves.size()); ++i) {
        const MoveRecord& move = moves[i];
        UIState::HistoryRow row{i + 1,
                                Labels::time(move.timestamp),
                                Labels::playerName(game.seatOf(i, move.player), session.getConfig()),
                                Labels::colorName(move.player),
                                Labels::coord(move.pos),
                                "",
                                "",
                                "",
                                captureEvent(move)};
        if (const Session::MoveSearch* search = session.getMoveSearch(i)) {
            row.searchTime = Labels::duration(search->ms);
            row.searchDepth = std::to_string(search->depth);
            row.searchNodes = Labels::number(search->nodes);
        }
        rows.push_back(row);
    }
    return rows;
}

}  // namespace

UIState buildUIState(const Session& session, const ViewState& view) {
    const Game& game = session.getGame();
    const Board& board = game.getBoard();
    UIState state;

    // Board
    state.stones = buildStones(game);
    state.showMoveNumbers = view.coachEnabled;
    state.overlays = buildOverlays(session, view.coachEnabled);
    state.currentPlayer = game.getCurrentPlayer();
    state.showProZone = game.getOpeningRule() == OpeningRule::PRO && game.getMoveCount() == 2 && !game.isGameOver();
    if (view.hoverPos && board.getCell(*view.hoverPos) == Cell::EMPTY && !game.isGameOver())
        state.hoverPos = view.hoverPos;
    state.showGhost = !session.isAiTurn() && !game.getChooser();
    const Session::SearchResult* debug = view.debugEnabled ? debugSearch(session) : nullptr;
    if (debug) {
        state.heatMap = debug->scores;
        state.topCandidates = topMoves(debug->scores, DEBUG_CANDIDATES);
        for (std::size_t i = 0; i < debug->line.size(); ++i)
            state.expectedLine.push_back(
                {debug->line[i], i % 2 == 0 ? debug->player : opponent(debug->player), static_cast<int>(i) + 1});
        state.debugSearch = UIState::SearchInfo{debug->ms, debug->depth, debug->nodes};
    }
    if (const auto live = session.getLiveSearch(); live && view.debugEnabled) {
        state.liveSearch = UIState::LiveSearchInfo{{live->ms, live->depth, live->nodes}, "", 0};
        if (live->best) {
            state.liveSearch->bestCoord = Labels::coord(live->best->pos);
            state.liveSearch->bestScore = live->best->score;
        }
    }

    // Side panel
    state.turnLabel = Labels::turn(game, session.getConfig());
    state.turnNumber = Labels::turnNumber(game);
    if (view.paused && !game.isGameOver()) state.turnNumber += " (pause)";
    state.isGameOver = game.isGameOver();
    state.config = session.getConfig();
    state.players = Labels::players(game, session.getConfig());
    state.coachEnabled = view.coachEnabled;
    state.debugEnabled = view.debugEnabled;
    state.blackCaptures = board.getCaptures(Player::BLACK);
    state.whiteCaptures = board.getCaptures(Player::WHITE);
    if (involvesAi(session.getConfig().mode)) {
        state.aiStats = session.getAiStats();
    } else if (const Session::SearchResult* analysis = session.getAnalysis(); view.coachEnabled && analysis) {
        state.suggestionSearch = UIState::SearchInfo{analysis->ms, analysis->depth, analysis->nodes};
    }
    if (const std::string hint = Labels::openingHint(game, session.getConfig()); !hint.empty())
        state.openingHint = hint;
    if (const auto& pending = game.getPendingWin())
        state.warning = Labels::endgameWarning(pending->winner, view.coachEnabled);
    if ((view.coachEnabled || view.debugEnabled) && state.hoverPos)
        state.hoveredCell = buildCellInfo(session, *state.hoverPos, debug);

    // Popups
    if (const std::optional<Seat> chooser = game.getChooser(); chooser && !session.isAiTurn()) {
        state.colorChoice = UIState::ColorChoiceInfo{Labels::playerName(*chooser, session.getConfig()), {}};
        for (ColorChoice choice : game.getChoiceOptions())
            state.colorChoice->options.push_back(Labels::colorChoice(choice));
    }
    state.popup = view.popup;
    state.popupMessage = view.popupMessage;
    if (view.popup == Popup::HISTORY) state.history = buildHistory(session);
    state.historyScroll = view.historyScroll;
    return state;
}
