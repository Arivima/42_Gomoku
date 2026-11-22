#include <utility>

#include "rendering/layout.hpp"
#include "rendering/renderers.hpp"

namespace {

constexpr const char* SHORTCUTS =
    "R Recommencer  |  Échap Quitter  |  Gauche/Droite Annuler/Rétablir  |  C Coach  |  D Debug  |  I Règles  |  "
    "H Historique  |  P Thème";

constexpr unsigned FONT_SIZE = 13u;
constexpr float PADDING_X = 20.f;
constexpr float RING_RADIUS = 7.f;
constexpr float RING_THICKNESS = 2.f;
constexpr float LEGEND_ITEM_W = 110.f;
constexpr float LABEL_GAP = 6.f;  // between a ring and its label

}  // namespace

void drawBottomBar(const RenderContext& ctx) {
    using namespace Layout;
    const Palette& p = ctx.palette;
    const float top = WINDOW_H - BOTTOM_BAR_H;
    const float centerY = top + BOTTOM_BAR_H / 2.f;

    Draw::rect(ctx, {{0.f, top}, {WINDOW_W, BOTTOM_BAR_H}}, p.surfaceSecondary);
    Draw::rect(ctx, {{0.f, top}, {WINDOW_W, 1.f}}, p.border);

    const std::pair<sf::Color, const char*> legend[] = {
        {p.ringLastMove, "dernier coup"},
        {p.ringForbidden, "interdit"},
        {p.ringThreat, "menace"},
    };
    float x = PADDING_X;
    for (const auto& [color, label] : legend) {
        Draw::ring(ctx, {x + RING_RADIUS, centerY}, RING_RADIUS, color, RING_THICKNESS);
        Draw::anchoredText(ctx, label, FONT_SIZE, {x + 2.f * RING_RADIUS + LABEL_GAP, centerY}, p.textSecondary,
                           {0.f, 0.5f});
        x += LEGEND_ITEM_W;
    }

    Draw::anchoredText(ctx, SHORTCUTS, FONT_SIZE, {WINDOW_W - PADDING_X, centerY}, p.textSecondary, {1.f, 0.5f});
}
