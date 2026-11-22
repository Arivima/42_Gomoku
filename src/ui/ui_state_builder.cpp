#include "ui/ui_state_builder.hpp"

#include <array>

#include "ui/labels.hpp"

namespace {

constexpr std::size_t DEBUG_CANDIDATES = 5;
constexpr const char* ENDGAME_WARNING = "Endgame capture rule activated!";

// Stones on the board, each with the number of the move that placed it.
std::vector<UIState::Stone> buildStones(const Game& game) {
    std::array<int, Board::SIZE * Board::SIZE> moveNumbers{};
    const auto& history = game.getMoveHistory();
    for (std::size_t i = 0; i < history.size(); ++i)
        moveNumbers[history[i].pos.y * Board::SIZE + history[i].pos.x] = static_cast<int>(i) + 1;

    std::vector<UIState::Stone> stones;
    for (int y = 0; y < Board::SIZE; ++y) {
        for (int x = 0; x < Board::SIZE; ++x) {
            const Cell cell = game.getBoard().getCell({x, y});
            if (cell != Cell::EMPTY) stones.push_back({{x, y}, cellToPlayer(cell), moveNumbers[y * Board::SIZE + x]});
        }
    }
    return stones;
}

// Last move, plus the coach rings: threats, forbidden cells and suggested moves.
std::vector<UIState::Overlay> buildOverlays(const Session& session, bool coachEnabled) {
    using Kind = UIState::OverlayKind;
    const Game& game = session.getGame();
    std::vector<UIState::Overlay> overlays;

    if (!game.getMoveHistory().empty()) overlays.push_back({game.getMoveHistory().back().pos, Kind::LAST_MOVE});
    if (!coachEnabled || game.isGameOver()) return overlays;

    for (Position pos : Rules::findThreats(game.getBoard(), game.getCurrentPlayer()))
        overlays.push_back({pos, Kind::THREAT});
    for (int y = 0; y < Board::SIZE; ++y)
        for (int x = 0; x < Board::SIZE; ++x)
            if (game.checkMoveValidity({x, y}) == MoveFailReason::DOUBLE_THREE)
                overlays.push_back({{x, y}, Kind::FORBIDDEN});
    for (const MoveScore& suggestion : selectSuggestions(session.getAnalysis()))
        overlays.push_back({suggestion.pos, Kind::SUGGESTION});
    return overlays;
}

UIState::CellInfo buildCellInfo(const Session& session, Position pos) {
    const MoveFailReason reason = session.getGame().checkMoveValidity(pos);
    const bool legal = (reason == MoveFailReason::NONE);

    std::optional<int> score;
    for (const MoveScore& s : session.getAnalysis())
        if (s.pos == pos) score = s.score;

    return {Labels::coord(pos), legal, legal ? "Legal" : "Illegal: " + Labels::failReason(reason), score};
}

std::vector<UIState::HistoryRow> buildHistory(const Session& session) {
    const auto& moves = session.getGame().getMoveHistory();
    std::vector<UIState::HistoryRow> rows;
    rows.reserve(moves.size());
    for (std::size_t i = 0; i < moves.size(); ++i) {
        const MoveRecord& move = moves[i];
        rows.push_back({static_cast<int>(i) + 1, Labels::time(move.timestamp),
                        Labels::playerName(move.player, session.getConfig()), Labels::colorName(move.player),
                        Labels::coord(move.pos),
                        move.captured.empty() ? "" : "captures " + std::to_string(move.captured.size())});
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
    if (view.hoverPos && board.getCell(*view.hoverPos) == Cell::EMPTY && !game.isGameOver())
        state.hoverPos = view.hoverPos;
    if (view.debugEnabled && !game.isGameOver()) {
        state.heatMap = session.getAnalysis();
        state.topCandidates = topMoves(state.heatMap, DEBUG_CANDIDATES);
    }

    // Side panel
    state.turnLabel = Labels::turn(game, session.getConfig());
    state.isGameOver = game.isGameOver();
    state.config = session.getConfig();
    state.coachEnabled = view.coachEnabled;
    state.debugEnabled = view.debugEnabled;
    state.blackCaptures = board.getCaptures(Player::BLACK);
    state.whiteCaptures = board.getCaptures(Player::WHITE);
    if (session.getConfig().mode == GameMode::HUMAN_VS_AI) state.aiStats = session.getAiStats();
    if (game.isEndgamePending()) state.warning = ENDGAME_WARNING;
    if (view.coachEnabled && state.hoverPos) state.hoveredCell = buildCellInfo(session, *state.hoverPos);

    // Popups
    state.popup = view.popup;
    state.popupMessage = view.popupMessage;
    if (view.popup == Popup::HISTORY) state.history = buildHistory(session);
    state.historyScroll = view.historyScroll;
    return state;
}
