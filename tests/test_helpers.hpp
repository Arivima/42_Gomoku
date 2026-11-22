#pragma once

#include <initializer_list>

#include "core/board.hpp"

// Test setup only: puts `player` stones on the board directly, bypassing the rules.
inline void place(Board& board, Player player, std::initializer_list<Position> stones) {
    for (Position pos : stones) board.setCell(pos, playerToCell(player));
}
