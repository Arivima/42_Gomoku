#pragma once

#include <array>

#include "core/types.hpp"

// Raw board state: the 19x19 grid and each player's capture count. No game rules here.
class Board {
public:
    static constexpr int SIZE = Gomoku::BOARD_SIZE;

    Cell getCell(Position pos) const;       // EMPTY when pos is off the board
    void setCell(Position pos, Cell cell);  // pos must be on the board

    int getCaptures(Player player) const;
    void addCaptures(Player player, int count);  // count is negative when undoing

    int getStoneCount() const { return m_stoneCount; }
    bool isFull() const { return m_stoneCount == SIZE * SIZE; }

private:
    std::array<Cell, SIZE * SIZE> m_cells{};
    int m_blackCaptures = 0;
    int m_whiteCaptures = 0;
    int m_stoneCount = 0;
};
