#pragma once

#include "rendering/draw_utils.hpp"
#include "ui/ui_state.hpp"

// Each renderer draws one region of the game screen from the frame snapshot.

// Grid, coordinates, stones, debug heat map, ring overlays and the hover ghost stone.
void drawBoard(const RenderContext& ctx, const UIState& state);

// Right side panel: turn, settings, captures, AI stats, endgame warning, hovered cell info.
void drawPanel(const RenderContext& ctx, const UIState& state);

// Bottom bar: legend of the board marks (debug marks too while debug is on), then keyboard shortcuts.
void drawBottomBar(const RenderContext& ctx, const UIState& state);

// The open popup, if any: illegal move, endgame capture, game over, rules or move history.
void drawPopup(const RenderContext& ctx, const UIState& state);
