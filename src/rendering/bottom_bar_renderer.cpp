#include "rendering/bottom_bar_renderer.hpp"

#include <string>
#include <utility>

#include "rendering/layout.hpp"

namespace {

constexpr const char* SHORTCUTS =
    "R Restart  |  Q Quit  |  Z Undo  |  A Redo  |  C Coach  |  D Debug  |  I Rules  |  H History  |  P Theme";

constexpr unsigned FONT_SIZE = 13u;
constexpr float PADDING_X = 20.f;
constexpr float RING_RADIUS = 7.f;
constexpr float RING_THICKNESS = 2.f;
constexpr float LEGEND_ITEM_W = 110.f;
constexpr float LABEL_GAP = 6.f;  // between a ring and its label

// Text starting at `leftCenter.x`, vertically centred on `leftCenter.y`.
void drawLabel(const RenderContext& ctx, const std::string& text, sf::Vector2f leftCenter) {
    sf::Text label(ctx.font, text, FONT_SIZE);
    const sf::FloatRect bounds = label.getLocalBounds();
    label.setOrigin({bounds.position.x, bounds.position.y + bounds.size.y / 2.f});
    label.setPosition(leftCenter);
    label.setFillColor(ctx.palette.textSecondary);
    ctx.target.draw(label);
}

}  // namespace

void drawBottomBar(const RenderContext& ctx) {
    using namespace Layout;
    const Palette& p = ctx.palette;
    const float top = WINDOW_H - BOTTOM_BAR_H;
    const float centerY = top + BOTTOM_BAR_H / 2.f;

    Draw::rect(ctx, {{0.f, top}, {WINDOW_W, BOTTOM_BAR_H}}, p.surfaceSecondary);
    Draw::rect(ctx, {{0.f, top}, {WINDOW_W, 1.f}}, p.border);

    const std::pair<sf::Color, const char*> legend[] = {
        {p.ringLastMove, "last move"},
        {p.ringForbidden, "forbidden"},
        {p.ringThreat, "threat"},
    };
    float x = PADDING_X;
    for (const auto& [color, label] : legend) {
        Draw::ring(ctx, {x + RING_RADIUS, centerY}, RING_RADIUS, color, RING_THICKNESS);
        drawLabel(ctx, label, {x + 2.f * RING_RADIUS + LABEL_GAP, centerY});
        x += LEGEND_ITEM_W;
    }

    const float shortcutsW = sf::Text(ctx.font, SHORTCUTS, FONT_SIZE).getLocalBounds().size.x;
    drawLabel(ctx, SHORTCUTS, {WINDOW_W - PADDING_X - shortcutsW, centerY});
}
