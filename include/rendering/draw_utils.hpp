#pragma once

#include <SFML/Graphics.hpp>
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
};

// Small drawing helpers shared by the renderers.
namespace Draw {

// UTF-8 text with its top-left corner at `pos`.
void text(const RenderContext& ctx, const std::string& utf8, unsigned size, sf::Vector2f pos, sf::Color color);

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

void circle(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color fill,
            sf::Color outline = sf::Color::Transparent, float outlineThickness = 0.f);

void ring(const RenderContext& ctx, sf::Vector2f center, float radius, sf::Color color, float thickness);

void stone(const RenderContext& ctx, sf::Vector2f center, float radius, Player player);

// Darkened backdrop, then a box centred on the board with an accent bar on top. Returns the box.
sf::FloatRect popupFrame(const RenderContext& ctx, sf::Vector2f size, sf::Color accent);

// Splits `text` into lines of at most `maxChars` characters, breaking at spaces.
std::vector<std::string> wrap(const std::string& text, std::size_t maxChars);

}  // namespace Draw
