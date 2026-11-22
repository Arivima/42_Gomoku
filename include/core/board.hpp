#pragma once

#include <array>

#include "core/types.hpp"

// Raw board state: the 19x19 grid and each player's capture count. No game rules here.
class Board {
public:
    Cell getCell(Position pos) const;       // EMPTY when pos is off the board
    void setCell(Position pos, Cell cell);  // pos must be on the board

    int getCaptures(Player player) const;
    void addCaptures(Player player, int count);  // count is negative when undoing

    int getStoneCount() const { return m_stoneCount; }
    bool isFull() const { return m_stoneCount == Gomoku::CELL_COUNT; }

private:
    std::array<Cell, Gomoku::CELL_COUNT> m_cells{};
    int m_blackCaptures = 0;
    int m_whiteCaptures = 0;
    int m_stoneCount = 0;
};
