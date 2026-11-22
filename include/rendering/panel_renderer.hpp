#pragma once

#include "rendering/draw_utils.hpp"
#include "ui/ui_state.hpp"

// Right side panel: turn, settings, captures, AI stats, endgame warning, hovered cell info.
void drawPanel(const RenderContext& ctx, const UIState& state);
