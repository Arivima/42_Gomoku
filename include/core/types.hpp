#pragma once

#include <array>
#include <cstdint>

#include "core/constants.hpp"

enum class Player : std::uint8_t { NONE = 0, BLACK = 1, WHITE = 2 };

enum class Cell : std::uint8_t { EMPTY = 0, BLACK = 1, WHITE = 2 };

inline Cell playerToCell(Player player) { return static_cast<Cell>(player); }
inline Player cellToPlayer(Cell cell) { return static_cast<Player>(cell); }
inline Player opponent(Player player) { return player == Player::BLACK ? Player::WHITE : Player::BLACK; }

struct Direction {
    int dx;
    int dy;
};

// The 4 line directions of the board: horizontal, vertical and both diagonals.
// Each line is scanned in both senses by also stepping with negative counts.
inline constexpr std::array<Direction, 4> DIRECTIONS{{{1, 0}, {0, 1}, {1, 1}, {1, -1}}};

struct Position {
    int x;
    int y;

    bool isValid() const { return x >= 0 && x < Gomoku::BOARD_SIZE && y >= 0 && y < Gomoku::BOARD_SIZE; }
    Position moved(Direction d, int steps = 1) const { return {x + d.dx * steps, y + d.dy * steps}; }
    int index() const { return y * Gomoku::BOARD_SIZE + x; }  // row-major, for flat arrays

    bool operator==(const Position& other) const { return x == other.x && y == other.y; }
    bool operator!=(const Position& other) const { return !(*this == other); }
};

// Every intersection, row by row.
inline constexpr std::array<Position, Gomoku::CELL_COUNT> ALL_POSITIONS = [] {
    std::array<Position, Gomoku::CELL_COUNT> all{};
    for (int i = 0; i < Gomoku::CELL_COUNT; ++i) all[i] = {i % Gomoku::BOARD_SIZE, i / Gomoku::BOARD_SIZE};
    return all;
}();
