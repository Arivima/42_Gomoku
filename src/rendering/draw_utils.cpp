#include "rendering/draw_utils.hpp"

#include <sstream>

#include "rendering/layout.hpp"

namespace {

constexpr float STONE_OUTLINE = 1.f;
constexpr float POPUP_OUTLINE = 2.f;
constexpr float POPUP_TOP_BAR_H = 4.f;

sf::Text makeText(const RenderContext& ctx, const std::string& utf8, unsigned size, sf::Color color) {
    sf::Text text(ctx.font, sf::String::fromUtf8(utf8.begin(), utf8.end()), size);
    text.setFillColor(color);
    return text;
}

}  // namespace

namespace Draw {

void text(const RenderContext& ctx, const std::string& utf8, unsigned size, sf::Vector2f pos, sf::Color color) {
    if (utf8.empty()) return;
    sf::Text label = makeText(ctx, utf8, size, color);
    label.setPosition(pos);
    ctx.target.draw(label);
}

sf::Vector2f anchoredText(const RenderContext& ctx, const std::string& utf8, unsigned size, sf::Vector2f pos,
                          sf::Color color, sf::Vector2f anchor) {
    sf::Text label = makeText(ctx, utf8, size, color);
    const sf::FloatRect bounds = label.getLocalBounds();
    label.setOrigin(bounds.position + sf::Vector2f{bounds.size.x * anchor.x, bounds.size.y * anchor.y});
    label.setPosition(pos);
    ctx.target.draw(label);
    return bounds.size;
}

void rect(const RenderContext& ctx, sf::FloatRect area, sf::Color fill, sf::Color outline, float outlineThickness) {
    sf::RectangleShape shape(area.size);
    shape.setPosition(area.position);
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(outlineThickness);
    ctx.target.draw(shape);
}

void circle(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color fill, sf::Color outline,
            float outlineThickness) {
    sf::CircleShape shape(radius);
    shape.setOrigin({radius, radius});
    shape.setPosition(center);
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(outlineThickness);
    ctx.target.draw(shape);
}

void ring(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color color, float thickness) {
    circle(ctx, center, radius, sf::Color::Transparent, color, thickness);
}

void stone(const RenderContext& ctx, sf::Vector2f center, float radius, Player player) {
    const Palette& p = ctx.palette;
    if (player == Player::BLACK)
        circle(ctx, center, radius, p.stoneBlack, p.stoneBlackOutline, STONE_OUTLINE);
    else
        circle(ctx, center, radius, p.stoneWhite, p.stoneWhiteOutline, STONE_OUTLINE);
}

sf::FloatRect popupFrame(const RenderContext& ctx, sf::Vector2f size, sf::Color accent) {
    rect(ctx, {{0.f, 0.f}, {Layout::WINDOW_W, Layout::WINDOW_H}}, ctx.palette.popupBackdrop);
    const sf::FloatRect box{{Layout::BOARD_CENTER_X - size.x / 2.f, Layout::BOARD_CENTER_Y - size.y / 2.f}, size};
    rect(ctx, box, ctx.palette.surface, accent, POPUP_OUTLINE);
    rect(ctx, {box.position, {size.x, POPUP_TOP_BAR_H}}, accent);
    return box;
}

std::vector<std::string> wrap(const std::string& text, std::size_t maxChars) {
    std::vector<std::string> lines;
    std::istringstream words(text);
    std::string word;
    std::string line;
    while (words >> word) {
        if (!line.empty() && line.size() + 1 + word.size() > maxChars) {
            lines.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

}  // namespace Draw
