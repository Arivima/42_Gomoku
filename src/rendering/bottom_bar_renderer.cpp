#include <cstdint>
#include <string>
#include <vector>

#include "rendering/layout.hpp"
#include "rendering/renderers.hpp"

namespace {

constexpr unsigned FONT_SIZE = 13u;
constexpr unsigned CROSS_FONT_SIZE = 20u;
constexpr float PADDING_X = 20.f;
constexpr float ROW_H = Layout::BOTTOM_BAR_H / 2.f;
constexpr float GLYPH_RADIUS = 7.f;
constexpr float RING_THICKNESS = 2.f;
constexpr float GLYPH_GAP = 6.f;                // between a glyph and its label
constexpr float ITEM_GAP = 22.f;                // between two legend items or shortcuts
constexpr float TEXT_RAISE = 0.7f * FONT_SIZE;  // from a row's centre to the top of its text

// How a board mark looks in the legend.
enum class Glyph { RING, CROSS, DISC, HEAT, SQUARE };

struct LegendItem {
    Glyph glyph;
    sf::Color color;
    const char* label;
};

sf::Color withAlpha(sf::Color color, std::uint8_t alpha) {
    color.a = alpha;
    return color;
}

// Draws the glyph centred on `center`; returns its width.
float drawGlyph(const RenderContext& ctx, const LegendItem& item, sf::Vector2f center) {
    ShapeBatch shapes;
    switch (item.glyph) {
        case Glyph::RING:
            Draw::ring(ctx, center, GLYPH_RADIUS, item.color, RING_THICKNESS);
            return 2.f * GLYPH_RADIUS;
        case Glyph::CROSS:
            Draw::centeredText(ctx, "×", CROSS_FONT_SIZE, center, item.color);
            return 2.f * GLYPH_RADIUS;
        case Glyph::SQUARE:
            Draw::rect(ctx,
                       {center - sf::Vector2f{GLYPH_RADIUS, GLYPH_RADIUS}, {2.f * GLYPH_RADIUS, 2.f * GLYPH_RADIUS}},
                       sf::Color::Transparent, item.color, RING_THICKNESS);
            return 2.f * GLYPH_RADIUS;
        case Glyph::DISC:
            shapes.disc(center, GLYPH_RADIUS, item.color);
            shapes.draw(ctx);
            return 2.f * GLYPH_RADIUS;
        case Glyph::HEAT:  // low score, then high score, as in the heat map (more opaque to stay readable)
            shapes.disc(center, GLYPH_RADIUS, withAlpha(ctx.palette.heatLow, 170));
            shapes.disc(center + sf::Vector2f{2.f * GLYPH_RADIUS + 2.f, 0.f}, GLYPH_RADIUS,
                        withAlpha(ctx.palette.heatHigh, 170));
            shapes.draw(ctx);
            return 4.f * GLYPH_RADIUS + 2.f;
    }
    return 0.f;
}

// Every mark the board can show; the debug ones only while the debug view is on.
void drawLegend(const RenderContext& ctx, const UIState& state, float centerY) {
    const Palette& p = ctx.palette;
    std::vector<LegendItem> items = {
        {Glyph::RING, p.ringLastMove, "dernier coup"},    {Glyph::RING, p.ringWinLine, "alignement gagnant"},
        {Glyph::CROSS, p.captureMark, "pierre capturée"}, {Glyph::RING, p.ringEndgame, "capture de fin"},
        {Glyph::RING, p.ringSuggestion, "suggestion"},    {Glyph::RING, p.ringThreat, "menace"},
        {Glyph::RING, p.ringForbidden, "double-trois"},
    };
    if (state.showProZone) items.push_back({Glyph::SQUARE, p.ringForbidden, "zone interdite (Pro)"});
    if (state.debugEnabled) {
        items.push_back({Glyph::DISC, p.candidateBadge, "top 5"});
        items.push_back({Glyph::HEAT, sf::Color::Transparent, "score faible / fort"});
        items.push_back({Glyph::DISC, withAlpha(p.stoneWhite, 150), "ligne prévue"});
    }

    float x = PADDING_X;
    for (const LegendItem& item : items) {
        const float glyphW = drawGlyph(ctx, item, {x + GLYPH_RADIUS, centerY});
        const float labelW =
            Draw::text(ctx, item.label, FONT_SIZE, {x + glyphW + GLYPH_GAP, centerY - TEXT_RAISE}, p.textSecondary);
        x += glyphW + GLYPH_GAP + labelW + ITEM_GAP;
    }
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

    Draw::rect(ctx, {{0.f, top}, {WINDOW_W, BOTTOM_BAR_H}}, p.surfaceSecondary);
    Draw::rect(ctx, {{0.f, top}, {WINDOW_W, 1.f}}, p.border);
    drawLegend(ctx, state, top + ROW_H / 2.f);
    drawShortcuts(ctx, state, top + ROW_H * 1.5f);
}
