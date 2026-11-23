#include <array>
#include <string>

#include "rendering/layout.hpp"
#include "rendering/renderers.hpp"
#include "ui/labels.hpp"

namespace {

using Layout::PANEL_W;
using Layout::PANEL_X;

constexpr const char* TITLE = "Gomoku";
constexpr float PANEL_TOP = 15.f;
constexpr float TITLE_BLOCK_H = 40.f;
constexpr float SEPARATOR_MARGIN = 6.f;  // above and below each separator line
constexpr float ROW_H = 24.f;
constexpr float VALUE_COLUMN = 150.f;  // label / value split of the settings rows

using Layout::FONT_HEADING;
using Layout::FONT_TEXT;
using Layout::FONT_TITLE;

constexpr float TURN_H = 44.f;
constexpr float TURN_STONE_RADIUS = 10.f;
constexpr float TURN_STONE_X = 20.f;
constexpr float TURN_NAME_X = 40.f;

constexpr float CAPTURE_STONE_RADIUS = 7.f;
constexpr float CAPTURE_NAME_X = 22.f;  // after the stone, from the value column
constexpr float CAPTURE_COUNT_X = 80.f;

constexpr std::array<float, 4> STATS_COLUMNS = {150.f, 205.f, 260.f, 315.f};  // last, min, max, average

constexpr std::size_t DEBUG_MOVES = 5;  // studied moves listed in the panel (all are on the board)
constexpr float RANK_COORD_X = 24.f;
constexpr float RANK_MEANING_X = 70.f;

constexpr float WARNING_PADDING = 10.f;
constexpr float WARNING_BODY_Y = 32.f;
constexpr float WARNING_LINE_H = 20.f;
constexpr std::size_t WARNING_WRAP = 52;

// Each section draws itself from `y` and returns the height it used.
using Section = float (*)(const RenderContext&, const UIState&, float);

float drawTitle(const RenderContext& ctx, float y) {
    Draw::anchoredText(ctx, TITLE, FONT_TITLE, {PANEL_X + PANEL_W / 2.f, y}, ctx.palette.text, {0.5f, 0.f});
    return TITLE_BLOCK_H;
}

// Separator line, then the section below it.
float drawSection(const RenderContext& ctx, const UIState& state, float y, Section section) {
    Draw::rect(ctx, {{PANEL_X, y + SEPARATOR_MARGIN}, {PANEL_W, 1.f}}, ctx.palette.border);
    const float separatorH = 2.f * SEPARATOR_MARGIN + 1.f;
    return separatorH + section(ctx, state, y + separatorH);
}

// The stone and name of who is to act on the left, the turn number on the right.
float drawTurn(const RenderContext& ctx, const UIState& state, float y) {
    const sf::Color color = ctx.palette.textOnAccent;
    Draw::rect(ctx, {{PANEL_X, y}, {PANEL_W, TURN_H}}, ctx.palette.accent);
    const float centerY = y + TURN_H / 2.f;
    if (!state.isGameOver) Draw::stone(ctx, {PANEL_X + TURN_STONE_X, centerY}, TURN_STONE_RADIUS, state.currentPlayer);
    Draw::anchoredText(ctx, state.turnLabel, FONT_HEADING, {PANEL_X + TURN_NAME_X, centerY}, color, {0.f, 0.5f});
    Draw::anchoredText(ctx, state.turnNumber, FONT_HEADING, {PANEL_X + PANEL_W - TURN_STONE_X, centerY}, color,
                       {1.f, 0.5f});
    return TURN_H;
}

float drawSettings(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    auto row = [&](int index, const std::string& label, const std::string& value, sf::Color valueColor) {
        const float rowY = y + index * ROW_H;
        Draw::text(ctx, label, FONT_TEXT, {PANEL_X, rowY}, p.textSecondary);
        Draw::text(ctx, value, FONT_TEXT, {PANEL_X + VALUE_COLUMN, rowY}, valueColor);
    };
    auto toggle = [&](int index, const std::string& label, bool on) {
        row(index, label, on ? "Activé" : "Désactivé", on ? p.accentActive : p.accentInactive);
    };
    row(0, "Mode :", Labels::gameMode(state.config.mode), p.text);
    row(1, "Noir / Blanc :", state.players, p.text);
    row(2, "Ouverture :", Labels::openingRule(state.config.openingRule), p.text);
    toggle(3, "Coach :", state.coachEnabled);
    toggle(4, "Debug :", state.debugEnabled);
    return 5 * ROW_H;
}

// One row per player, laid out like the settings: what was captured, then who has how many of
// the 10 stones that win.
float drawCaptures(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    auto row = [&](int index, const std::string& label, Player capturer, int count) {
        const float rowY = y + index * ROW_H, valueX = PANEL_X + VALUE_COLUMN;
        Draw::text(ctx, label, FONT_TEXT, {PANEL_X, rowY}, p.textSecondary);
        Draw::stone(ctx, {valueX + CAPTURE_STONE_RADIUS, rowY + CAPTURE_STONE_RADIUS + 2.f}, CAPTURE_STONE_RADIUS,
                    capturer);
        Draw::text(ctx, Labels::colorName(capturer), FONT_TEXT, {valueX + CAPTURE_NAME_X, rowY}, p.text);
        Draw::text(ctx, std::to_string(count) + " / " + std::to_string(Gomoku::CAPTURE_WIN), FONT_TEXT,
                   {valueX + CAPTURE_COUNT_X, rowY}, p.text);
    };
    row(0, "Blanches capturées :", Player::BLACK, state.blackCaptures);
    row(1, "Noires capturées :", Player::WHITE, state.whiteCaptures);
    return 2 * ROW_H;
}

// The timer the subject requires: how long the AI took for its last move, the extremes and the
// average (red above the 500 ms the subject allows). Every move's time is in the history.
float drawAiStats(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    auto row = [&](int index, const std::string& label, const std::array<std::string, 4>& cells, sf::Color color,
                   sf::Color averageColor) {
        const float rowY = y + index * ROW_H;
        Draw::text(ctx, label, FONT_TEXT, {PANEL_X, rowY}, p.textSecondary);
        for (std::size_t i = 0; i < cells.size(); ++i)
            Draw::text(ctx, cells[i], FONT_TEXT, {PANEL_X + STATS_COLUMNS[i], rowY},
                       i + 1 == cells.size() ? averageColor : color);
    };
    row(0, "Réflexion de l'IA :", {"dernier", "min", "max", "moyenne"}, p.textSecondary, p.textSecondary);
    if (state.aiStats) {
        const AiStats& s = *state.aiStats;
        const auto num = [](int value) { return std::to_string(value); };
        row(1, "Temps :",
            {Labels::duration(s.lastMs), Labels::duration(s.minMs), Labels::duration(s.maxMs),
             Labels::duration(s.avgMs)},
            p.text, s.avgMs > AI_TIME_LIMIT_MS ? p.accentDanger : p.text);
        row(2, "Profondeur :", {num(s.lastDepth), num(s.minDepth), num(s.maxDepth), num(s.avgDepth)}, p.text, p.text);
    }
    return 3 * ROW_H;
}

// "128 ms, profondeur 4, 12 345 positions évaluées"
std::string searchSummary(const UIState::SearchInfo& search) {
    return Labels::duration(search.ms) + ", profondeur " + std::to_string(search.depth) + ", " +
           Labels::number(search.nodes) + " positions évaluées";
}

// Hotseat: how long the search behind the move suggestions took.
float drawSuggestionTime(const RenderContext& ctx, const UIState& state, float y) {
    const UIState::SearchInfo& search = *state.suggestionSearch;
    Draw::text(ctx, "Temps de calcul des suggestions", FONT_TEXT, {PANEL_X, y}, ctx.palette.text);
    Draw::text(ctx, searchSummary(search), FONT_TEXT, {PANEL_X, y + ROW_H}, ctx.palette.text);
    return 2 * ROW_H;
}

// A framed note: a title, then the wrapped text.
float drawNote(const RenderContext& ctx, float y, const std::string& title, const std::string& text,
               sf::Color background, sf::Color accent) {
    const std::vector<std::string> lines = Draw::wrap(text, WARNING_WRAP);
    const float height = WARNING_BODY_Y + lines.size() * WARNING_LINE_H + WARNING_PADDING;
    Draw::rect(ctx, {{PANEL_X, y}, {PANEL_W, height}}, background, accent, 2.f);
    Draw::text(ctx, title, FONT_TEXT, {PANEL_X + WARNING_PADDING, y + WARNING_PADDING}, accent);
    float lineY = y + WARNING_BODY_Y;
    for (const std::string& line : lines) {
        Draw::text(ctx, line, FONT_TEXT, {PANEL_X + WARNING_PADDING, lineY}, ctx.palette.text);
        lineY += WARNING_LINE_H;
    }
    return height;
}

float drawOpening(const RenderContext& ctx, const UIState& state, float y) {
    return drawNote(ctx, y, "Ouverture " + Labels::openingRule(state.config.openingRule), *state.openingHint,
                    ctx.palette.surface, ctx.palette.accent);
}

float drawWarning(const RenderContext& ctx, const UIState& state, float y) {
    return drawNote(ctx, y, "Capture de fin de partie", *state.warning, ctx.palette.surface, ctx.palette.markEndgame);
}

float drawCellInfo(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    const UIState::CellInfo& info = *state.hoveredCell;
    Draw::text(ctx, "Case " + info.coord + " :", FONT_TEXT, {PANEL_X, y}, p.textSecondary);
    Draw::text(ctx, info.legality, FONT_TEXT, {PANEL_X + VALUE_COLUMN, y},
               info.isLegal ? p.accentActive : p.accentDanger);
    if (info.evaluation.empty()) return ROW_H;
    Draw::text(ctx, "Avis de l'IA :", FONT_TEXT, {PANEL_X, y + ROW_H}, p.textSecondary);
    Draw::text(ctx, info.evaluation, FONT_TEXT, {PANEL_X + VALUE_COLUMN, y + ROW_H}, p.text);
    return 2 * ROW_H;
}

// The first `count` moves of a search, one per row: rank, cell, what the score means.
float drawRankedMoves(const RenderContext& ctx, const std::vector<UIState::RankedMove>& moves, std::size_t count,
                      float y) {
    count = std::min(count, moves.size());
    for (std::size_t i = 0; i < count; ++i) {
        const float rowY = y + i * ROW_H;
        Draw::text(ctx, std::to_string(moves[i].rank), FONT_TEXT, {PANEL_X, rowY}, ctx.palette.textSecondary);
        Draw::text(ctx, Labels::coord(moves[i].pos), FONT_TEXT, {PANEL_X + RANK_COORD_X, rowY}, ctx.palette.text);
        Draw::text(ctx, moves[i].meaning, FONT_TEXT, {PANEL_X + RANK_MEANING_X, rowY}, ctx.palette.text);
    }
    return count * ROW_H;
}

// Coach: the moves it suggests (green discs on the board), best first.
float drawSuggestions(const RenderContext& ctx, const UIState& state, float y) {
    Draw::text(ctx, "Coups suggérés par le coach", FONT_TEXT, {PANEL_X, y}, ctx.palette.markSuggestion);
    return ROW_H + drawRankedMoves(ctx, state.suggestions, state.suggestions.size(), y + ROW_H);
}

// Debug: the search running right now, refreshed every frame.
float drawLiveSearch(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    const UIState::LiveSearchInfo& live = *state.liveSearch;
    Draw::text(ctx, "Recherche en cours", FONT_TEXT, {PANEL_X, y}, p.accent);
    Draw::text(ctx, searchSummary(live.search), FONT_TEXT, {PANEL_X, y + ROW_H}, p.text);
    const std::string best =
        live.bestCoord.empty() ? "aucun pour l'instant" : live.bestCoord + ", " + Labels::scoreMeaning(live.bestScore);
    Draw::text(ctx, "Meilleur coup provisoire : " + best, FONT_TEXT, {PANEL_X, y + 2 * ROW_H}, p.textSecondary);
    return 3 * ROW_H;
}

// Debug: what the AI looked at (gray discs on the board): its best moves, and the line of play
// it expects. The search's time and depth are only repeated here when no other block shows them.
float drawDebug(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    const float top = y;
    Draw::text(ctx,
               involvesAi(state.config.mode) ? "Coups étudiés par l'IA à son dernier coup"
                                             : "Coups étudiés par l'IA pour cette position",
               FONT_TEXT, {PANEL_X, y}, p.accent);
    y += ROW_H;
    if (!state.aiStats && !state.suggestionSearch) {
        Draw::text(ctx, searchSummary(*state.debugSearch), FONT_TEXT, {PANEL_X, y}, p.textSecondary);
        y += ROW_H;
    }
    y += drawRankedMoves(ctx, state.studiedMoves, DEBUG_MOVES, y);
    std::string line = "Ligne prévue :";
    for (const UIState::Stone& step : state.expectedLine) line += " " + Labels::coord(step.pos);
    Draw::text(ctx, line, FONT_TEXT, {PANEL_X, y}, p.textSecondary);
    return y + ROW_H - top;
}

}  // namespace

void drawPanel(const RenderContext& ctx, const UIState& state) {
    using namespace Layout;
    const float panelLeft = PANEL_X - PANEL_MARGIN;
    Draw::rect(ctx, {{panelLeft, 0.f}, {WINDOW_W - panelLeft, WINDOW_H}}, ctx.palette.surface);

    float y = PANEL_TOP;
    y += drawTitle(ctx, y);
    y += drawSection(ctx, state, y, drawTurn);
    y += drawSection(ctx, state, y, drawSettings);
    y += drawSection(ctx, state, y, drawCaptures);
    if (involvesAi(state.config.mode)) y += drawSection(ctx, state, y, drawAiStats);
    if (state.suggestionSearch) y += drawSection(ctx, state, y, drawSuggestionTime);
    if (state.openingHint) y += drawSection(ctx, state, y, drawOpening);
    if (state.warning) y += drawSection(ctx, state, y, drawWarning);
    if (!state.suggestions.empty()) y += drawSection(ctx, state, y, drawSuggestions);
    if (state.hoveredCell) y += drawSection(ctx, state, y, drawCellInfo);
    if (state.liveSearch) y += drawSection(ctx, state, y, drawLiveSearch);
    if (state.debugSearch) drawSection(ctx, state, y, drawDebug);
}
