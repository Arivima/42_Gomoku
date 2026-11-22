#include "rendering/panel_renderer.hpp"

#include <array>
#include <string>

#include "rendering/layout.hpp"
#include "ui/labels.hpp"

namespace {

using Layout::PANEL_W;
using Layout::PANEL_X;

constexpr const char* TITLE = "Gomoku";
constexpr float PANEL_TOP = 15.f;
constexpr float TITLE_BLOCK_H = 40.f;
constexpr float TITLE_UNDERLINE_GAP = 6.f;
constexpr float SEPARATOR_MARGIN = 6.f;  // above and below each separator line
constexpr float ROW_H = 24.f;
constexpr float VALUE_COLUMN = 150.f;  // label / value split of the settings rows

constexpr unsigned FONT_TITLE = 22u;
constexpr unsigned FONT_TURN = 15u;
constexpr unsigned FONT_BODY = 14u;
constexpr unsigned FONT_SMALL = 13u;

constexpr float TURN_H = 44.f;
constexpr float TURN_STONE_RADIUS = 10.f;
constexpr float TURN_STONE_X = 20.f;

constexpr float CAPTURE_STONE_RADIUS = 7.f;
constexpr float CAPTURE_COLUMN = 110.f;
constexpr float CAPTURE_COLUMN_GAP = 55.f;
constexpr float CAPTURE_TEXT_OFFSET = 12.f;

constexpr std::array<float, 4> STATS_COLUMNS = {70.f, 140.f, 210.f, 280.f};  // last, min, max, avg

constexpr float WARNING_H = 110.f;
constexpr float WARNING_PADDING = 10.f;
constexpr float WARNING_BODY_Y = 32.f;
constexpr float WARNING_LINE_H = 20.f;
constexpr std::size_t WARNING_WRAP = 40;

// Each section draws itself from `y` and returns the height it used.
using Section = float (*)(const RenderContext&, const UIState&, float);

float drawTitle(const RenderContext& ctx, float y) {
    sf::Text title(ctx.font, TITLE, FONT_TITLE);
    const sf::FloatRect bounds = title.getLocalBounds();
    const float centerX = PANEL_X + PANEL_W / 2.f;
    title.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y});
    title.setPosition({centerX, y});
    title.setFillColor(ctx.palette.text);
    ctx.target.draw(title);
    Draw::rect(ctx, {{centerX - bounds.size.x / 2.f, y + bounds.size.y + TITLE_UNDERLINE_GAP}, {bounds.size.x, 2.f}},
               ctx.palette.accent);
    return TITLE_BLOCK_H;
}

// Separator line, then the section below it.
float drawSection(const RenderContext& ctx, const UIState& state, float y, Section section) {
    Draw::rect(ctx, {{PANEL_X, y + SEPARATOR_MARGIN}, {PANEL_W, 1.f}}, ctx.palette.border);
    const float separatorH = 2.f * SEPARATOR_MARGIN + 1.f;
    return separatorH + section(ctx, state, y + separatorH);
}

float drawTurn(const RenderContext& ctx, const UIState& state, float y) {
    Draw::rect(ctx, {{PANEL_X, y}, {PANEL_W, TURN_H}}, ctx.palette.accent);
    const float centerY = y + TURN_H / 2.f;
    if (!state.isGameOver) Draw::stone(ctx, {PANEL_X + TURN_STONE_X, centerY}, TURN_STONE_RADIUS, state.currentPlayer);
    Draw::centeredText(ctx, state.turnLabel, FONT_TURN, {PANEL_X + PANEL_W / 2.f, centerY}, ctx.palette.textOnAccent);
    return TURN_H;
}

float drawSettings(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    auto row = [&](int index, const std::string& label, const std::string& value, sf::Color valueColor) {
        const float rowY = y + index * ROW_H;
        Draw::text(ctx, label, FONT_BODY, {PANEL_X, rowY}, p.textSecondary);
        Draw::text(ctx, value, FONT_BODY, {PANEL_X + VALUE_COLUMN, rowY}, valueColor);
    };
    auto toggle = [&](int index, const std::string& label, bool on) {
        row(index, label, on ? "Active" : "Inactive", on ? p.accentActive : p.accentInactive);
    };
    row(0, "Mode :", Labels::gameMode(state.config.mode), p.text);
    row(1, "Opening rule :", Labels::openingRule(state.config.openingRule), p.text);
    toggle(2, "AI Coach :", state.coachEnabled);
    toggle(3, "Debug :", state.debugEnabled);
    return 4 * ROW_H;
}

// Stones captured by each player, next to that player's stone.
float drawCaptures(const RenderContext& ctx, const UIState& state, float y) {
    Draw::text(ctx, "Captures", FONT_BODY, {PANEL_X, y}, ctx.palette.text);
    auto counter = [&](float x, Player player, int count) {
        Draw::stone(ctx, {x, y + CAPTURE_STONE_RADIUS + 1.f}, CAPTURE_STONE_RADIUS, player);
        Draw::text(ctx, std::to_string(count), FONT_BODY, {x + CAPTURE_TEXT_OFFSET, y}, ctx.palette.text);
    };
    counter(PANEL_X + CAPTURE_COLUMN, Player::WHITE, state.whiteCaptures);
    counter(PANEL_X + CAPTURE_COLUMN + CAPTURE_COLUMN_GAP, Player::BLACK, state.blackCaptures);
    return ROW_H;
}

float drawAiStats(const RenderContext& ctx, const UIState& state, float y) {
    auto row = [&](float rowY, const std::string& label, const std::array<std::string, 4>& cells, sf::Color color) {
        Draw::text(ctx, label, FONT_SMALL, {PANEL_X, rowY}, color);
        for (std::size_t i = 0; i < cells.size(); ++i)
            Draw::text(ctx, cells[i], FONT_SMALL, {PANEL_X + STATS_COLUMNS[i], rowY}, color);
    };
    row(y, "Stats", {"last", "min", "max", "avg"}, ctx.palette.textSecondary);

    if (state.aiStats) {
        const AiStats& s = *state.aiStats;
        auto ms = [](float value) { return std::to_string(static_cast<int>(value)) + "ms"; };
        auto num = [](int value) { return std::to_string(value); };
        row(y + ROW_H, "Timer", {ms(s.lastMs), ms(s.minMs), ms(s.maxMs), ms(s.avgMs)}, ctx.palette.text);
        row(y + 2 * ROW_H, "Depth", {num(s.lastDepth), num(s.minDepth), num(s.maxDepth), num(s.avgDepth)},
            ctx.palette.text);
    }
    return 3 * ROW_H;
}

float drawWarning(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    Draw::rect(ctx, {{PANEL_X, y}, {PANEL_W, WARNING_H}}, p.warningBackground, p.accentWarning, 2.f);
    Draw::text(ctx, "! Warning", FONT_BODY, {PANEL_X + WARNING_PADDING, y + WARNING_PADDING}, p.warningText);

    float lineY = y + WARNING_BODY_Y;
    for (const std::string& line : Draw::wrap(*state.warning, WARNING_WRAP)) {
        Draw::text(ctx, line, FONT_SMALL, {PANEL_X + WARNING_PADDING, lineY}, p.text);
        lineY += WARNING_LINE_H;
    }
    return WARNING_H;
}

float drawCellInfo(const RenderContext& ctx, const UIState& state, float y) {
    const Palette& p = ctx.palette;
    const UIState::CellInfo& info = *state.hoveredCell;
    Draw::text(ctx, "Cell info", FONT_BODY, {PANEL_X, y}, p.accent);
    Draw::text(ctx, info.coord, FONT_SMALL, {PANEL_X, y + ROW_H}, p.text);
    Draw::text(ctx, info.legality, FONT_SMALL, {PANEL_X, y + 2 * ROW_H},
               info.isLegal ? p.accentActive : p.accentDanger);
    if (info.score)
        Draw::text(ctx, "Score: " + std::to_string(*info.score), FONT_SMALL, {PANEL_X, y + 3 * ROW_H}, p.textSecondary);
    return 4 * ROW_H;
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
    if (state.config.mode == GameMode::HUMAN_VS_AI) y += drawSection(ctx, state, y, drawAiStats);
    if (state.warning) y += drawSection(ctx, state, y, drawWarning);
    if (state.hoveredCell) drawSection(ctx, state, y, drawCellInfo);
}
