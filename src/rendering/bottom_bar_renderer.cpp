#include <cstdint>
#include <string>
#include <vector>

#include "rendering/layout.hpp"
#include "rendering/renderers.hpp"

namespace {

constexpr unsigned FONT_SIZE = Layout::FONT_TEXT;
constexpr unsigned CROSS_FONT_SIZE = 20u;
constexpr float PADDING_X = 20.f;
constexpr float ROW_H = Layout::BOTTOM_BAR_H / 3.f;
constexpr float GLYPH_RADIUS = 7.f;
constexpr float RING_THICKNESS = 2.f;
constexpr float LINE_THICKNESS = 4.f;
constexpr float GLYPH_GAP = 6.f;                // between a glyph and its label
constexpr float ITEM_GAP = 22.f;                // between two legend items or shortcuts
constexpr float TEXT_RAISE = 0.7f * FONT_SIZE;  // from a row's centre to the top of its text

sf::Color withAlpha(sf::Color color, std::uint8_t alpha) {
    color.a = alpha;
    return color;
}

// How a board mark looks in the legend: the same shapes as on the board.
enum class Glyph { DOT, LINE, CROSS, NO_ENTRY, RING, DISC, SQUARE };

struct LegendItem {
    Glyph glyph;
    sf::Color color;
    const char* label;
};

void drawGlyph(const RenderContext& ctx, const LegendItem& item, sf::Vector2f center) {
    const sf::Vector2f half{GLYPH_RADIUS, GLYPH_RADIUS};
    switch (item.glyph) {
        case Glyph::DOT:
            Draw::disc(ctx, center, GLYPH_RADIUS / 2.f, item.color);
            break;
        case Glyph::LINE:
            Draw::line(ctx, center - sf::Vector2f{GLYPH_RADIUS, 0.f}, center + sf::Vector2f{GLYPH_RADIUS, 0.f},
                       LINE_THICKNESS, item.color);
            break;
        case Glyph::CROSS:
            Draw::cross(ctx, center, CROSS_FONT_SIZE, item.color);
            break;
        case Glyph::NO_ENTRY:
            Draw::noEntry(ctx, center, GLYPH_RADIUS, item.color);
            break;
        case Glyph::RING:
            Draw::ring(ctx, center, GLYPH_RADIUS, item.color, RING_THICKNESS);
            break;
        case Glyph::DISC:
            Draw::disc(ctx, center, GLYPH_RADIUS, item.color);
            break;
        case Glyph::SQUARE:
            Draw::rect(ctx, {center - half, 2.f * half}, sf::Color::Transparent, item.color, RING_THICKNESS);
            break;
    }
}

void drawLegendRow(const RenderContext& ctx, const std::vector<LegendItem>& items, float centerY) {
    float x = PADDING_X;
    for (const LegendItem& item : items) {
        drawGlyph(ctx, item, {x + GLYPH_RADIUS, centerY});
        const float labelX = x + 2.f * GLYPH_RADIUS + GLYPH_GAP;
        x = labelX + Draw::text(ctx, item.label, FONT_SIZE, {labelX, centerY - TEXT_RAISE}, ctx.palette.textSecondary) +
            ITEM_GAP;
    }
}

// Every mark the board can show: the facts of the game always, the coach's and the debug view's
// marks while they are on.
void drawLegend(const RenderContext& ctx, const UIState& state, float firstRowY) {
    const Palette& p = ctx.palette;
    std::vector<LegendItem> game = {{Glyph::DOT, p.markLastMove, "dernier coup"},
                                    {Glyph::LINE, p.markWinLine, "alignement gagnant"},
                                    {Glyph::LINE, p.markEndgame, "alignement qui peut être cassé"},
                                    {Glyph::CROSS, p.markCaptured, "pierre capturée"}};
    if (state.showProZone) game.push_back({Glyph::SQUARE, p.markForbidden, "zone interdite (Pro)"});

    std::vector<LegendItem> aids;
    if (state.coachEnabled)
        aids = {{Glyph::DISC, p.markSuggestion, "coup suggéré"},
                {Glyph::RING, p.markThreat, "menace adverse"},
                {Glyph::CROSS, p.markThreat, "paire en danger"},
                {Glyph::NO_ENTRY, p.markForbidden, "double-trois interdit"},
                {Glyph::DISC, p.markEndgame, "capture qui sauve"}};
    if (state.debugEnabled) {
        aids.push_back({Glyph::DISC, p.markStudied, "coup étudié par l'IA"});
        aids.push_back({Glyph::DISC, withAlpha(p.stoneWhite, 150), "ligne prévue"});
    }
    drawLegendRow(ctx, game, firstRowY);
    drawLegendRow(ctx, aids, firstRowY + ROW_H);
}

// "Échap quitter", "C coach"...: the key in plain text, its action dimmed.
void drawShortcuts(const RenderContext& ctx, const UIState& state, float centerY) {
    struct Shortcut {
        const char* key;
        const char* action;
    };
    std::vector<Shortcut> shortcuts = {
        {"Clic", "jouer"}, {"R", "recommencer"}, {"Échap", "quitter"}, {"Gauche / Droite", "annuler / rétablir"},
        {"C", "coach"},    {"D", "debug"},       {"I", "règles"},      {"H", "historique"},
        {"P", "thème"},
    };
    if (state.config.mode == GameMode::AI_VS_AI) shortcuts.push_back({"Espace", "pause"});
    const Palette& p = ctx.palette;
    float x = PADDING_X;
    for (const Shortcut& shortcut : shortcuts) {
        const float top = centerY - TEXT_RAISE;
        const float keyW = Draw::text(ctx, shortcut.key, FONT_SIZE, {x, top}, p.text);
        const float actionW = Draw::text(ctx, shortcut.action, FONT_SIZE, {x + keyW + GLYPH_GAP, top}, p.textSecondary);
        x += keyW + GLYPH_GAP + actionW + ITEM_GAP;
    }
}

}  // namespace

void drawBottomBar(const RenderContext& ctx, const UIState& state) {
    using namespace Layout;
    const Palette& p = ctx.palette;
    const float top = WINDOW_H - BOTTOM_BAR_H;

    Draw::rect(ctx, {{0.f, top}, {WINDOW_W, BOTTOM_BAR_H}}, p.surface);
    Draw::rect(ctx, {{0.f, top}, {WINDOW_W, 1.f}}, p.border);
    drawLegend(ctx, state, top + ROW_H / 2.f);
    drawShortcuts(ctx, state, top + ROW_H * 2.5f);
}
