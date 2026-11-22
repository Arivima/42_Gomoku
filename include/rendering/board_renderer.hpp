#pragma once

#include "rendering/draw_utils.hpp"
#include "ui/ui_state.hpp"

// Grid, coordinates, stones, debug heat map, ring overlays and the hover ghost stone.
void drawBoard(const RenderContext& ctx, const UIState& state);
