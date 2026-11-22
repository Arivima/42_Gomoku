#pragma once

#include "rendering/draw_utils.hpp"
#include "ui/ui_state.hpp"

// The open popup, if any: illegal move, endgame capture, game over, rules or move history.
void drawPopup(const RenderContext& ctx, const UIState& state);
