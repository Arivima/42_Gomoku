#pragma once

#include <SFML/System/Vector2.hpp>
#include <optional>

#include "app/game_config.hpp"
#include "rendering/draw_utils.hpp"

// Game setup screen: mode, who starts (against the AI) and opening rule.
class StartScreen {
public:
    void reset() { m_config = GameConfig{}; }

    // Updates the selection; returns the configuration once "Start game" is clicked.
    std::optional<GameConfig> handleClick(sf::Vector2f pos);

    void draw(const RenderContext& ctx) const;

private:
    GameConfig m_config;
};
