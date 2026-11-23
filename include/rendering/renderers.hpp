#pragma once

#include "rendering/draw_utils.hpp"
#include "ui/ui_state.hpp"

// Each renderer draws one region of the game screen from the frame snapshot.

// Grid, coordinates, stones, the marks on them (see the legend) and the hover ghost stone.
void drawBoard(const RenderContext& ctx, const UIState& state);

// Right side panel: turn, settings, captures, AI stats, endgame warning, hovered cell info.
void drawPanel(const RenderContext& ctx, const UIState& state);

// Bottom bar: legend of the board marks (the coach's and debug's while they are on), then keyboard shortcuts.
void drawBottomBar(const RenderContext& ctx, const UIState& state);

// The open popup, if any: illegal move, endgame capture, game over, rules or move history;
// otherwise the Swap / Swap2 color choice when a human must make it.
void drawPopup(const RenderContext& ctx, const UIState& state);

// Index of the color-choice button under `point`, among `count` buttons.
std::optional<std::size_t> choiceButtonAt(sf::Vector2f point, std::size_t count);
