#pragma once

#include <array>

#include "ai/search_board.hpp"

// Chooses which moves the search looks at, and in which order. This is what makes a deep search
// affordable: alpha-beta prunes most when the best move comes first, and most positions only
// have a handful of moves that matter.
//
// Each candidate is rated from the windows of 5 through its cell: what it builds for the player
// (attack), what it takes away from the opponent (defense), and the pairs it captures.
// Threats then narrow the list, because ignoring them loses on the spot:
//   - a move that wins now is the only one worth playing;
//   - if the opponent is one stone from a five, only blocking it or capturing can help;
//   - if the opponent is one move from an open four, the answers are blocking it, making a
//     four of one's own, or capturing.
// Otherwise the best `width` moves are kept. Forbidden double-threes are never in the list: the
// search follows the rules of the game at every depth.
struct RatedMove {
    int index;
    int score;
};

struct MoveList {
    std::array<RatedMove, Gomoku::CELL_COUNT> moves;
    int count = 0;

    const RatedMove* begin() const { return moves.data(); }
    const RatedMove* end() const { return moves.data() + count; }
};

// What playing a cell does, for the player and against the opponent.
struct MoveRating {
    int score = 0;
    bool wins = false;            // completes a five, or captures the 10th stone
    bool makesFour = false;       // leaves the player one stone from a five
    bool blocksFive = false;      // the opponent would complete a five here
    bool blocksFour = false;      // the opponent would get one stone from a five here
    bool blocksOpenFour = false;  // ... with two ways to complete it
    bool captures = false;
    bool mayBeDoubleThree = false;  // builds a three in two directions without capturing: to check
};

MoveRating rateMove(const SearchBoard& board, int index, int color);

// The moves worth searching for `color`, best first, at most `width` of them.
// `adjacentOnly`: only the cells right next to a stone are considered.
// `capturesOnly`: the opponent has aligned five, only captures are allowed (endgame capture rule).
void generateMoves(const SearchBoard& board, int color, int width, bool adjacentOnly, bool capturesOnly, MoveList& out);
