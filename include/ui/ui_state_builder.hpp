#pragma once

#include "app/session.hpp"
#include "ui/ui_state.hpp"
#include "ui/view_state.hpp"

// Snapshot of the session and the interface state for the renderers.
UIState buildUIState(const Session& session, const ViewState& view);
