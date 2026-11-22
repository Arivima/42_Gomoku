#pragma once

#include <array>
#include <cstdint>

#include "core/board.hpp"

// The board the AI searches on. Unlike Board, it is built to place a stone and take it back
// thousands of times per second: no allocation, no bounds checks, exact undo.
//
// Cells are stored with a wall all around the 19x19 grid, so walking along a line stops on a wall
// like on an opponent stone, and a neighbour is just `index + step`.
//
// Evaluation. A five needs 5 cells in a row, so every window of 5 cells along a line that holds
// stones of one color only is a five that can still happen, worth more the fuller it is
// (WINDOW_SCORE). An open three sits in more such windows than a blocked one, so openness counts
// without special cases. The board keeps the total up to date: a stone only changes the 4 lines
// through its cell, and only those are scanned again.
class SearchBoard {
public:
    static constexpr int WIDTH = Gomoku::BOARD_SIZE + 2;
    static constexpr int CELL_COUNT = WIDTH * WIDTH;
    static constexpr int CANDIDATE_REACH = 2;  // empty cells this close to a stone are worth searching
    enum : std::uint8_t { EMPTY = 0, BLACK = 1, WHITE = 2, WALL = 3 };  // colors match Cell and Player

    // The 4 line directions as index steps; the 8 neighbours are these and their opposites.
    static constexpr std::array<int, 4> LINE_STEPS{1, WIDTH, WIDTH + 1, WIDTH - 1};

    static constexpr std::array<int, 6> WINDOW_SCORE{0, 1, 6, 40, 250, 10000};       // by stones in the window
    static constexpr std::array<int, 6> CAPTURE_SCORE{0, 30, 80, 200, 600, 100000};  // by pairs captured

    // Windows of each color: their score (Black's minus White's), and how many hold 4 or 5 stones.
    struct LineValue {
        int score = 0;
        std::array<int, 3> fours{}, fives{};  // indexed by color
    };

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
    // An empty cell near a stone: the only moves the search considers. Within CANDIDATE_REACH of
    // a stone, or only right next to one (`adjacentOnly`: far fewer cells, for the deep positions).
    bool isCandidate(int index, bool adjacentOnly = false) const {
        return m_cells[index] == EMPTY && (adjacentOnly ? m_adjacent : m_near)[index] > 0;
    }

    // The rule of the game, read on this board: playing `index` makes two free-threes at once.
    bool isDoubleThree(int index, int color) const;

    // Pairs `color` would capture by playing `index`.
    int countCapturedPairs(int index, int color) const;

    Move place(int index, int color);  // puts the stone and removes the pairs it captures
    void undo(const Move& move);

    // Zobrist hash of the stones and the capture counts: a number that identifies the position,
    // updated by one XOR per stone placed or removed. `hash(color)` also tells whose turn it is.
    std::uint64_t hash(int colorToMove) const;

    // How good the position is for `color`: its windows and captures minus the opponent's.
    int evaluate(int color) const;
    int fours(int color) const { return m_total.fours[color]; }         // windows one stone short of a five
    bool hasFive(int color) const { return m_total.fives[color] > 0; }  // five or more aligned
    LineValue evaluateFromScratch() const;                              // every line scanned again (tests)
    const LineValue& total() const { return m_total; }

private:
    std::array<std::uint8_t, CELL_COUNT> m_cells;
    std::array<std::uint8_t, CELL_COUNT> m_near{};      // stones within CANDIDATE_REACH of each cell
    std::array<std::uint8_t, CELL_COUNT> m_adjacent{};  // stones right next to each cell
    std::array<int, 3> m_captures{};                    // indexed by color
    std::array<LineValue, 112> m_lines{};               // 19 rows, 19 columns, 37 + 37 diagonals
    LineValue m_total;                                  // their sum
    std::uint64_t m_hash = 0;

    void put(int index, int color);
    void lift(int index);
    void addNear(int index, int delta);
    void setCaptures(int color, int count);
    void refreshLines(int index);
    LineValue scanLine(int line) const;
};
