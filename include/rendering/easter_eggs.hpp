#pragma once

#include <SFML/Graphics.hpp>
#include <array>

#include "rendering/draw_utils.hpp"

// Hidden themes, purely cosmetic: rainbow colors (Entrée), cats (K), dogs (G). Pressing the same key
// again goes back to the normal theme. Cats and dogs replace the stones and drift across the window.
class EasterEggs {
public:
    EasterEggs();  // loads the animal images; without them, the stones stay plain

    bool handleKey(sf::Keyboard::Key key);                    // true if the key switched a theme
    bool isActive() const { return m_theme != Theme::NONE; }  // animated: the window redraws every frame

    Palette palette(const Palette& base) const;             // the theme's colors, or `base`
    std::array<const sf::Texture*, 2> stoneImages() const;  // black and white stones, or none
    void drawDecorations(const RenderContext& ctx) const;

private:
    enum class Theme { NONE, RAINBOW, CATS, DOGS };
    enum Image { CAT_BLACK, CAT_WHITE, DOG_BLACK, DOG_WHITE, IMAGE_COUNT };

    Theme m_theme = Theme::NONE;
    sf::Clock m_clock;  // drives the animations
    std::array<sf::Texture, IMAGE_COUNT> m_images;
    std::array<bool, IMAGE_COUNT> m_loaded{};

    const sf::Texture* animal(bool white) const;  // the current theme's animal, if it has one
};
