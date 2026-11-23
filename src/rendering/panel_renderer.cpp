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

constexpr std::array<float, 4> STATS_COLUMNS = {100.f, 170.f, 240.f, 310.f};  // last, min, max, avg

constexpr float DEBUG_ROW_H = 20.f;
constexpr float DEBUG_COLUMN_W = 190.f;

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

// The timer the subject requires: how long the AI takes per move (average must stay under 500 ms).
float drawAiStats(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    auto row = [&](float rowY, const std::string& label, const std::array<std::string, 4>& cells,
                   const std::array<sf::Color, 4>& colors, sf::Color labelColor) {
        Draw::text(ctx, label, FONT_TEXT, {PANEL_X, rowY}, labelColor);
        for (std::size_t i = 0; i < cells.size(); ++i)
            Draw::text(ctx, cells[i], FONT_TEXT, {PANEL_X + STATS_COLUMNS[i], rowY}, colors[i]);
    };
    const std::array<sf::Color, 4> secondary{p.textSecondary, p.textSecondary, p.textSecondary, p.textSecondary};
    const std::array<sf::Color, 4> plain{p.text, p.text, p.text, p.text};
    Draw::text(ctx, "Temps de réflexion de l'IA", FONT_TEXT, {PANEL_X, y}, p.text);
    row(y + ROW_H, "", {"dernier", "min", "max", "moyenne"}, secondary, p.textSecondary);

    if (state.aiStats) {
        const AiStats& s = *state.aiStats;
        auto num = [](int value) { return std::to_string(value); };
        const sf::Color avgColor = s.avgMs > AI_TIME_LIMIT_MS ? p.accentDanger : p.text;
        row(y + 2 * ROW_H, "Temps",
            {Labels::duration(s.lastMs), Labels::duration(s.minMs), Labels::duration(s.maxMs),
             Labels::duration(s.avgMs)},
            {p.text, p.text, p.text, avgColor}, p.text);
        row(y + 3 * ROW_H, "Profondeur", {num(s.lastDepth), num(s.minDepth), num(s.maxDepth), num(s.avgDepth)}, plain,
            p.text);
    }
    return 4 * ROW_H;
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
    return drawNote(ctx, y, "Capture de fin de partie", *state.warning, ctx.palette.warningBackground,
                    ctx.palette.warningText);
}

float drawCellInfo(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    const UIState::CellInfo& info = *state.hoveredCell;
    const sf::Vector2f label =
        Draw::anchoredText(ctx, "Case " + info.coord + " : ", FONT_TEXT, {PANEL_X, y + 2.f}, p.text, {0.f, 0.f});
    Draw::anchoredText(ctx, info.legality, FONT_TEXT, {PANEL_X + label.x + 4.f, y + 2.f},
                       info.isLegal ? p.accentActive : p.accentDanger, {0.f, 0.f});
    if (!info.score) return ROW_H;
    Draw::text(ctx, "Score IA : " + std::to_string(*info.score), FONT_TEXT, {PANEL_X, y + ROW_H}, p.textSecondary);
    return 2 * ROW_H;
}

// Debug: the search running right now, refreshed every frame.
float drawLiveSearch(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    const UIState::LiveSearchInfo& live = *state.liveSearch;
    Draw::text(ctx, "Recherche en cours", FONT_TEXT, {PANEL_X, y}, p.accent);
    Draw::text(ctx, searchSummary(live.search), FONT_TEXT, {PANEL_X, y + ROW_H}, p.text);
    const std::string best = live.bestCoord.empty()
                                 ? "aucun pour l'instant"
                                 : live.bestCoord + "  (score " + std::to_string(live.bestScore) + ")";
    Draw::text(ctx, "Meilleur coup provisoire : " + best, FONT_TEXT, {PANEL_X, y + 2 * ROW_H}, p.textSecondary);
    return 3 * ROW_H;
}

// Debug: the search behind the heat map, and its best moves in two columns ("1.  J8   score 420").
float drawDebug(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    const UIState::SearchInfo& search = *state.debugSearch;
    Draw::text(ctx, involvesAi(state.config.mode) ? "Recherche du dernier coup de l'IA" : "Recherche de la position",
               FONT_TEXT, {PANEL_X, y}, p.accent);
    Draw::text(ctx, searchSummary(search), FONT_TEXT, {PANEL_X, y + ROW_H}, p.text);

    for (std::size_t rank = 0; rank < state.topCandidates.size(); ++rank) {
        const MoveScore& move = state.topCandidates[rank];
        const sf::Vector2f pos{PANEL_X + (rank % 2) * DEBUG_COLUMN_W, y + 2 * ROW_H + (rank / 2) * DEBUG_ROW_H};
        Draw::text(ctx, std::to_string(rank + 1) + ".  " + Labels::coord(move.pos), FONT_TEXT, pos, p.text);
        Draw::text(ctx, "score " + std::to_string(move.score), FONT_TEXT, pos + sf::Vector2f{60.f, 0.f},
                   p.textSecondary);
    }
    const std::size_t rows = (state.topCandidates.size() + 1) / 2;
    std::string line = "Ligne prévue :";
    for (const UIState::Stone& step : state.expectedLine) line += " " + Labels::coord(step.pos);
    Draw::text(ctx, line, FONT_TEXT, {PANEL_X, y + 2 * ROW_H + rows * DEBUG_ROW_H + 4.f}, p.text);
    return 3 * ROW_H + rows * DEBUG_ROW_H;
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
    if (state.hoveredCell) y += drawSection(ctx, state, y, drawCellInfo);
    if (state.liveSearch) y += drawSection(ctx, state, y, drawLiveSearch);
    if (state.debugSearch) drawSection(ctx, state, y, drawDebug);
}
