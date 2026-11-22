#include "rendering/easter_eggs.hpp"

#include <cmath>

#include "rendering/layout.hpp"

namespace {

constexpr const char* IMAGE_PATHS[] = {"assets/images/cat_black.png", "assets/images/cat_white.png",
                                       "assets/images/dog_black.png", "assets/images/dog_white.png"};

constexpr int DECORATION_COUNT = 10;
constexpr float DECORATION_MARGIN = 80.f;  // they leave the window this far before wrapping around
constexpr std::uint8_t DECORATION_ALPHA = 110;

// Repeatable pseudo-random value in [0, 1) for decoration `i`, parameter `k`.
float noise(int i, int k) {
    const float x = std::sin(static_cast<float>(i * 12.9898 + k * 78.233)) * 43758.547f;
    return x - std::floor(x);
}

// `value` wrapped into [-margin, length + margin).
float wrap(float value, float length) {
    const float span = length + 2.f * DECORATION_MARGIN;
    return std::fmod(std::fmod(value + DECORATION_MARGIN, span) + span, span) - DECORATION_MARGIN;
}

}  // namespace

EasterEggs::EasterEggs() {
    for (int i = 0; i < IMAGE_COUNT; ++i) {
        m_loaded[i] = m_images[i].loadFromFile(IMAGE_PATHS[i]);
        m_images[i].setSmooth(true);
    }
}

bool EasterEggs::handleKey(sf::Keyboard::Key key) {
    Theme theme = Theme::NONE;
    if (key == sf::Keyboard::Key::Enter)
        theme = Theme::RAINBOW;
    else if (key == sf::Keyboard::Key::K)
        theme = Theme::CATS;
    else if (key == sf::Keyboard::Key::G)
        theme = Theme::DOGS;
    else
        return false;
    m_theme = (m_theme == theme) ? Theme::NONE : theme;
    m_clock.restart();
    return true;
}

Palette EasterEggs::palette(const Palette& base) const {
    switch (m_theme) {
        case Theme::RAINBOW:
            return Palette::rainbow(m_clock.getElapsedTime().asSeconds());
        case Theme::CATS:
            return Palette::cats();
        case Theme::DOGS:
            return Palette::dogs();
        case Theme::NONE:
            break;
    }
    return base;
}

const sf::Texture* EasterEggs::animal(bool white) const {
    if (m_theme != Theme::CATS && m_theme != Theme::DOGS) return nullptr;
    const int black = (m_theme == Theme::CATS) ? CAT_BLACK : DOG_BLACK;
    if (!m_loaded[black] || !m_loaded[black + 1]) return nullptr;
    return &m_images[black + (white ? 1 : 0)];
}

std::array<const sf::Texture*, 2> EasterEggs::stoneImages() const { return {animal(false), animal(true)}; }

// White animals tinted with the theme's colors, each drifting and spinning along its own path.
void EasterEggs::drawDecorations(const RenderContext& ctx) const {
    const sf::Texture* texture = animal(true);
    if (!texture) return;
    const float t = m_clock.getElapsedTime().asSeconds();
    const sf::Color tints[] = {ctx.palette.accent, ctx.palette.boardLine, ctx.palette.border};
    for (int i = 0; i < DECORATION_COUNT; ++i) {
        const sf::Vector2f start{noise(i, 0) * Layout::WINDOW_W, noise(i, 1) * Layout::WINDOW_H};
        const sf::Vector2f velocity{(noise(i, 2) - 0.5f) * 120.f, (noise(i, 3) - 0.5f) * 120.f};
        const sf::Vector2f pos{wrap(start.x + velocity.x * t, Layout::WINDOW_W),
                               wrap(start.y + velocity.y * t, Layout::WINDOW_H)};
        sf::Color tint = tints[i % 3];
        tint.a = DECORATION_ALPHA;
        Draw::image(ctx, *texture, pos, 40.f + noise(i, 4) * 40.f, (noise(i, 5) - 0.5f) * 90.f * t, tint);
    }
}
