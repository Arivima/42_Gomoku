#pragma once

#include <array>
#include <cstdint>

#include "core/board.hpp"

// The board the AI searches on. Unlike Board, it is built to place a stone and take it back
// thousands of times per second: no allocation, no bounds checks, exact undo.
//
// Cells are stored with a wall all around the 19x19 grid, so walking along a line stops on a wall
// like on an opponent stone, and a neighbour is just `index + step`.
class SearchBoard {
public:
    static constexpr int WIDTH = Gomoku::BOARD_SIZE + 2;
    static constexpr int CELL_COUNT = WIDTH * WIDTH;
    static constexpr int CANDIDATE_REACH = 2;  // empty cells this close to a stone are worth searching
    enum : std::uint8_t { EMPTY = 0, BLACK = 1, WHITE = 2, WALL = 3 };  // colors match Cell and Player

    // The 4 line directions as index steps; the 8 neighbours are these and their opposites.
    static constexpr std::array<int, 4> LINE_STEPS{1, WIDTH, WIDTH + 1, WIDTH - 1};

    // What place() changed, so undo() can restore it exactly.
    struct Move {
        int index;
        int color;
        int capturedCount = 0;
        std::array<int, 16> captured{};  // at most one pair in each of the 8 directions
    };

    explicit SearchBoard(const Board& board);

    static int indexOf(Position pos) { return (pos.y + 1) * WIDTH + pos.x + 1; }
    static Position positionOf(int index) { return {index % WIDTH - 1, index / WIDTH - 1}; }
    static int colorOf(Player player) { return static_cast<int>(player); }
    static int opponentOf(int color) { return BLACK + WHITE - color; }

    int at(int index) const { return m_cells[index]; }
    int captures(int color) const { return m_captures[color]; }  // stones captured by `color`
    // An empty cell near a stone: the only moves the search considers.
    bool isCandidate(int index) const { return m_cells[index] == EMPTY && m_near[index] > 0; }

    // Pairs `color` would capture by playing `index`.
    int countCapturedPairs(int index, int color) const;

    Move place(int index, int color);  // puts the stone and removes the pairs it captures
    void undo(const Move& move);

private:
    std::array<std::uint8_t, CELL_COUNT> m_cells;
    std::array<std::uint8_t, CELL_COUNT> m_near{};  // stones within CANDIDATE_REACH of each cell
    std::array<int, 3> m_captures{};                // indexed by color

    void put(int index, int color);
    void lift(int index);
    void addNear(int index, int delta);
};
