#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "core/types.hpp"
#include "ui/palette.hpp"

// What every renderer needs to draw.
struct RenderContext {
    sf::RenderTarget& target;
    const sf::Font& font;
    const Palette& palette;
    const sf::Texture& disc;  // white anti-aliased disc, see Draw::makeDiscTexture()
    // Easter eggs: images drawn instead of the black and white stones (both or neither).
    std::array<const sf::Texture*, 2> stoneImages{};
};

// Rectangles and discs drawn in a single call, in the order they were added. Hundreds of
// separate shapes cost about 2 us each; a batch draws them all in a few microseconds.
class ShapeBatch {
public:
    void rect(sf::FloatRect area, sf::Color color);
    void disc(sf::Vector2f center, float radius, sf::Color color);
    void stone(sf::Vector2f center, float radius, Player player, const Palette& palette);
    void draw(const RenderContext& ctx) const;

private:
    sf::VertexArray m_vertices{sf::PrimitiveType::Triangles};
    void quad(sf::FloatRect area, sf::FloatRect textureArea, sf::Color color);
};

// Small drawing helpers shared by the renderers.
namespace Draw {

// UTF-8 text with its top-left corner at `pos`. Texts drawn at the same y share a baseline.
// Returns the width of the text.
float text(const RenderContext& ctx, const std::string& utf8, unsigned size, sf::Vector2f pos, sf::Color color);

// UTF-8 text placed so that the point `anchor` of its bounds lands on `pos`. The anchor goes from
// {0, 0} (top-left) to {1, 1} (bottom-right): {0.5, 0} centres the text under `pos`, {1, 0.5}
// right-aligns it on `pos`... Returns the size of the text.
sf::Vector2f anchoredText(const RenderContext& ctx, const std::string& utf8, unsigned size, sf::Vector2f pos,
                          sf::Color color, sf::Vector2f anchor);

// UTF-8 text centred on `center`.
inline void centeredText(const RenderContext& ctx, const std::string& utf8, unsigned size, sf::Vector2f center,
                         sf::Color color) {
    anchoredText(ctx, utf8, size, center, color, {0.5f, 0.5f});
}

void rect(const RenderContext& ctx, sf::FloatRect area, sf::Color fill, sf::Color outline = sf::Color::Transparent,
          float outlineThickness = 0.f);

void ring(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color color, float thickness);
void disc(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color color);
void line(const RenderContext& ctx, sf::Vector2f from, sf::Vector2f to, float thickness, sf::Color color);
// A cross of the given font size (captures), and a no-entry sign (forbidden move).
void cross(const RenderContext& ctx, sf::Vector2f center, unsigned size, sf::Color color);
void noEntry(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color color);

// A stone: a disc with an outline, or its image when the context has stone images.
void stone(const RenderContext& ctx, sf::Vector2f center, float radius, Player player);

// `texture` scaled to `size` (longest side), centred on `center`, rotated and tinted.
void image(const RenderContext& ctx, const sf::Texture& texture, sf::Vector2f center, float size, float degrees = 0.f,
           sf::Color tint = sf::Color::White);

// The texture behind ShapeBatch: a white disc with an anti-aliased edge, tinted when drawn.
sf::Texture makeDiscTexture();

// A surface box with an accent outline and an accent bar on top.
void frame(const RenderContext& ctx, sf::FloatRect box, sf::Color accent);

// Darkened backdrop, then a frame centred on the board. Returns the box.
sf::FloatRect popupFrame(const RenderContext& ctx, sf::Vector2f size, sf::Color accent);

// Splits `text` into lines of at most `maxChars` characters, breaking at spaces.
std::vector<std::string> wrap(const std::string& text, std::size_t maxChars);

}  // namespace Draw
