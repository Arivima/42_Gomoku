#include "rendering/draw_utils.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <sstream>

#include "rendering/layout.hpp"

namespace {

constexpr unsigned DISC_TEXTURE_SIZE = 128;
// Solid white texels in the middle of the disc, used to draw plain rectangles in the same batch.
const sf::FloatRect DISC_FULL{{0.f, 0.f}, {DISC_TEXTURE_SIZE, DISC_TEXTURE_SIZE}};
const sf::FloatRect DISC_CENTER{{DISC_TEXTURE_SIZE / 2.f - 1.f, DISC_TEXTURE_SIZE / 2.f - 1.f}, {2.f, 2.f}};
constexpr float STONE_OUTLINE = 1.f;
constexpr float POPUP_OUTLINE = 2.f;
constexpr float POPUP_TOP_BAR_H = 4.f;

sf::Text makeText(const RenderContext& ctx, const std::string& utf8, unsigned size, sf::Color color) {
    sf::Text text(ctx.font, sf::String::fromUtf8(utf8.begin(), utf8.end()), size);
    text.setFillColor(color);
    return text;
}

}  // namespace

void ShapeBatch::rect(sf::FloatRect area, sf::Color color) { quad(area, DISC_CENTER, color); }

void ShapeBatch::disc(sf::Vector2f center, float radius, sf::Color color) {
    quad({center - sf::Vector2f{radius, radius}, {2.f * radius, 2.f * radius}}, DISC_FULL, color);
}

void ShapeBatch::stone(sf::Vector2f center, float radius, Player player, const Palette& p) {
    const bool black = (player == Player::BLACK);
    disc(center, radius + STONE_OUTLINE, black ? p.stoneBlackOutline : p.stoneWhiteOutline);
    disc(center, radius, black ? p.stoneBlack : p.stoneWhite);
}

void ShapeBatch::draw(const RenderContext& ctx) const { ctx.target.draw(m_vertices, &ctx.disc); }

void ShapeBatch::quad(sf::FloatRect area, sf::FloatRect textureArea, sf::Color color) {
    const sf::Vector2f p0 = area.position, p1 = area.position + area.size;
    const sf::Vector2f t0 = textureArea.position, t1 = textureArea.position + textureArea.size;
    const sf::Vertex topLeft{p0, color, t0}, topRight{{p1.x, p0.y}, color, {t1.x, t0.y}};
    const sf::Vertex bottomRight{p1, color, t1}, bottomLeft{{p0.x, p1.y}, color, {t0.x, t1.y}};
    for (const sf::Vertex& v : {topLeft, topRight, bottomRight, topLeft, bottomRight, bottomLeft}) m_vertices.append(v);
}

namespace Draw {

float text(const RenderContext& ctx, const std::string& utf8, unsigned size, sf::Vector2f pos, sf::Color color) {
    if (utf8.empty()) return 0.f;
    sf::Text label = makeText(ctx, utf8, size, color);
    label.setPosition(pos);
    ctx.target.draw(label);
    const sf::FloatRect bounds = label.getLocalBounds();
    return bounds.position.x + bounds.size.x;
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

void ring(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color color, float thickness) {
    sf::CircleShape shape(radius);
    shape.setOrigin({radius, radius});
    shape.setPosition(center);
    shape.setFillColor(sf::Color::Transparent);
    shape.setOutlineColor(color);
    shape.setOutlineThickness(thickness);
    ctx.target.draw(shape);
}

void disc(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color color) {
    ShapeBatch batch;
    batch.disc(center, radius, color);
    batch.draw(ctx);
}

void line(const RenderContext& ctx, sf::Vector2f from, sf::Vector2f to, float thickness, sf::Color color) {
    const sf::Vector2f delta = to - from;
    sf::RectangleShape shape({delta.length(), thickness});
    shape.setOrigin({0.f, thickness / 2.f});
    shape.setPosition(from);
    shape.setRotation(delta.angle());
    shape.setFillColor(color);
    ctx.target.draw(shape);
}

void cross(const RenderContext& ctx, sf::Vector2f center, unsigned size, sf::Color color) {
    centeredText(ctx, "×", size, center, color);
}

void noEntry(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color color) {
    disc(ctx, center, radius, color);
    rect(ctx, {center - sf::Vector2f{radius * 0.6f, radius * 0.2f}, {radius * 1.2f, radius * 0.4f}},
         ctx.palette.textOnAccent);
}

void stone(const RenderContext& ctx, sf::Vector2f center, float radius, Player player) {
    if (const sf::Texture* texture = ctx.stoneImages[player == Player::BLACK ? 0 : 1]) {
        image(ctx, *texture, center, 2.f * (radius + STONE_OUTLINE));
        return;
    }
    ShapeBatch batch;
    batch.stone(center, radius, player, ctx.palette);
    batch.draw(ctx);
}

void image(const RenderContext& ctx, const sf::Texture& texture, sf::Vector2f center, float size, float degrees,
           sf::Color tint) {
    const sf::Vector2f textureSize(texture.getSize());
    const float scale = size / std::max(textureSize.x, textureSize.y);
    sf::Sprite sprite(texture);
    sprite.setOrigin(textureSize / 2.f);
    sprite.setScale({scale, scale});
    sprite.setPosition(center);
    sprite.setRotation(sf::degrees(degrees));
    sprite.setColor(tint);
    ctx.target.draw(sprite);
}

sf::Texture makeDiscTexture() {
    sf::Image image({DISC_TEXTURE_SIZE, DISC_TEXTURE_SIZE}, sf::Color::Transparent);
    const float center = DISC_TEXTURE_SIZE / 2.f;
    for (unsigned y = 0; y < DISC_TEXTURE_SIZE; ++y) {
        for (unsigned x = 0; x < DISC_TEXTURE_SIZE; ++x) {
            const float distance = std::hypot(x + 0.5f - center, y + 0.5f - center);
            const float coverage = std::clamp(center - distance, 0.f, 1.f);  // 1-texel soft edge
            image.setPixel({x, y}, sf::Color(255, 255, 255, static_cast<std::uint8_t>(coverage * 255.f)));
        }
    }
    sf::Texture texture(image);
    texture.setSmooth(true);
    (void)texture.generateMipmap();  // keeps the edge smooth once scaled down to stone size
    return texture;
}

void frame(const RenderContext& ctx, sf::FloatRect box, sf::Color accent) {
    rect(ctx, box, ctx.palette.surface, accent, POPUP_OUTLINE);
    rect(ctx, {box.position, {box.size.x, POPUP_TOP_BAR_H}}, accent);
}

sf::FloatRect popupFrame(const RenderContext& ctx, sf::Vector2f size, sf::Color accent) {
    rect(ctx, {{0.f, 0.f}, {Layout::WINDOW_W, Layout::WINDOW_H}}, ctx.palette.popupBackdrop);
    const sf::FloatRect box{{Layout::BOARD_CENTER_X - size.x / 2.f, Layout::BOARD_CENTER_Y - size.y / 2.f}, size};
    frame(ctx, box, accent);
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
