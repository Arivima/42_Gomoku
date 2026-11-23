#pragma once

#include <SFML/System/Vector2.hpp>
#include <cmath>

#include "core/types.hpp"

// Screen geometry shared by the app and the renderers, in logical pixels.
// The view keeps this size when the window is resized, so these values never change.
namespace Layout {

inline constexpr float WINDOW_W = 1200.f;
inline constexpr float WINDOW_H = 820.f;

inline constexpr float BOTTOM_BAR_H = 78.f;  // three rows: legend of the game, of the coach and debug marks, shortcuts
inline constexpr float PANEL_X = 810.f;      // left edge of the side panel content
inline constexpr float PANEL_W = 380.f;
inline constexpr float PANEL_MARGIN = 15.f;  // the panel background starts this far left of PANEL_X

inline constexpr float CELL_SIZE = 38.f;
inline constexpr float BOARD_PADDING = 20.f;  // wood around the grid
inline constexpr float GRID_SIZE = CELL_SIZE * (Gomoku::BOARD_SIZE - 1);
// Top-left intersection, so that the grid is centred left of the panel and above the bottom bar.
inline constexpr float GRID_X = (PANEL_X - GRID_SIZE) / 2.f;
inline constexpr float GRID_Y = (WINDOW_H - BOTTOM_BAR_H - GRID_SIZE) / 2.f;
inline constexpr float BOARD_CENTER_X = GRID_X + GRID_SIZE / 2.f;
inline constexpr float BOARD_CENTER_Y = GRID_Y + GRID_SIZE / 2.f;

inline constexpr int HISTORY_VISIBLE_ROWS = 12;

// Text styles of the side panel: one title, one heading, and a single size for everything else
// (plain text in the text color, labels in the secondary color).
inline constexpr unsigned FONT_TITLE = 26u;
inline constexpr unsigned FONT_HEADING = 18u;
inline constexpr unsigned FONT_TEXT = 14u;

inline sf::Vector2f boardToScreen(Position pos) { return {GRID_X + pos.x * CELL_SIZE, GRID_Y + pos.y * CELL_SIZE}; }

// Nearest intersection; may be off the board (check isValid()).
inline Position screenToBoard(sf::Vector2f point) {
    return {static_cast<int>(std::floor((point.x - GRID_X) / CELL_SIZE + 0.5f)),
            static_cast<int>(std::floor((point.y - GRID_Y) / CELL_SIZE + 0.5f))};
}

}  // namespace Layout
