#include "ai/move_generator.hpp"

#include <algorithm>

namespace {

constexpr int REACH = Gomoku::WIN_LENGTH - 1;  // a window through a cell extends this far on each side

// Scores by stones already in the best window through the cell (0 to 3; 4 is a win or a must-block),
// depending on whether several windows are that full ("open": more than one way to go on).
constexpr int ATTACK[4] = {1, 15, 80, 1500};
constexpr int ATTACK_OPEN[4] = {2, 30, 1200, 40000};
constexpr int DEFENSE[4] = {1, 8, 40, 800};
constexpr int DEFENSE_OPEN[4] = {2, 16, 400, 20000};
constexpr int SCORE_WIN = 1'000'000;
constexpr int SCORE_BLOCK_FIVE = 500'000;
constexpr int SCORE_CAPTURE = 2500;  // per pair

// The fullest window of `color` through a cell along one direction: stones in it, and how many
// windows are that full. Windows holding a stone of the other color (or a wall) do not count.
struct Shape {
    int stones = -1;
    int windows = 0;

    void add(int count) {
        if (count > stones)
            *this = {count, 1};
        else if (count == stones)
            ++windows;
    }
};

}  // namespace

MoveRating rateMove(const SearchBoard& board, int index, int color) {
    const int opponent = SearchBoard::opponentOf(color);
    MoveRating rating;
    int threes = 0;  // directions where the move lines up three stones or more

    for (int step : SearchBoard::LINE_STEPS) {
        // The cells of the line around `index`, as far as the walls allow.
        int back = 0, forward = 0;
        while (back < REACH && board.at(index - (back + 1) * step) != SearchBoard::WALL) ++back;
        while (forward < REACH && board.at(index + (forward + 1) * step) != SearchBoard::WALL) ++forward;

        // Stones of each color in the window [first, first + 4], slid one cell at a time.
        Shape mine, theirs;
        int own = 0, other = 0;
        const auto count = [&](int offset, int sign) {
            const int cell = board.at(index + offset * step);
            own += sign * (cell == color);
            other += sign * (cell == opponent);
        };
        for (int i = -back; i < -back + REACH && i <= forward; ++i) count(i, 1);
        for (int first = -back; first + REACH <= forward; ++first) {
            count(first + REACH, 1);
            if (other == 0) mine.add(own);
            if (own == 0) theirs.add(other);
            count(first, -1);
        }

        if (mine.stones == 4)
            rating.wins = true;
        else if (mine.stones >= 0)
            rating.score += (mine.windows > 1 ? ATTACK_OPEN : ATTACK)[mine.stones];
        rating.makesFour |= (mine.stones == 3);
        threes += (mine.stones >= 2);

        if (theirs.stones == 4)
            rating.blocksFive = true;
        else if (theirs.stones >= 0)
            rating.score += (theirs.windows > 1 ? DEFENSE_OPEN : DEFENSE)[theirs.stones];
        rating.blocksFour |= (theirs.stones == 3);
        rating.blocksOpenFour |= (theirs.stones == 3 && theirs.windows > 1);
    }

    const int pairs = board.countCapturedPairs(index, color);
    rating.captures = pairs > 0;
    rating.mayBeDoubleThree = threes >= 2 && !rating.captures;
    rating.wins |= board.captures(color) + 2 * pairs >= Gomoku::CAPTURE_WIN;
    rating.score += pairs * SCORE_CAPTURE + rating.wins * SCORE_WIN + rating.blocksFive * SCORE_BLOCK_FIVE;
    return rating;
}

void generateMoves(const SearchBoard& board, int color, int width, bool adjacentOnly, bool capturesOnly,
                   MoveList& out) {
    std::array<MoveRating, Gomoku::CELL_COUNT> ratings;
    bool anyWin = false, anyBlockFive = false, anyBlockOpenFour = false;
    out.count = 0;
    for (int index = 0; index < SearchBoard::CELL_COUNT; ++index) {
        if (!board.isCandidate(index, adjacentOnly)) continue;
        const MoveRating rating = rateMove(board, index, color);
        if (capturesOnly && !rating.captures) continue;
        if (rating.mayBeDoubleThree && board.isDoubleThree(index, color)) continue;  // forbidden
        anyWin |= rating.wins;
        anyBlockFive |= rating.blocksFive;
        anyBlockOpenFour |= rating.blocksOpenFour;
        ratings[out.count] = rating;
        out.moves[out.count++] = {index, rating.score};
    }

    // Forced answers. A five can only be undone by a capture that reaches 10 stones, so while the
    // opponent is far from that, a winning move is the only one worth looking at.
    const bool safeWin = anyWin && board.captures(SearchBoard::opponentOf(color)) < Gomoku::CAPTURE_WIN - 2;
    const auto keep = [&](const MoveRating& r) {
        if (capturesOnly) return true;
        if (safeWin) return r.wins;
        if (anyWin) return true;
        if (anyBlockFive) return r.blocksFive || r.captures;
        if (anyBlockOpenFour) return r.blocksFour || r.makesFour || r.captures;
        return true;
    };
    int kept = 0;
    for (int i = 0; i < out.count; ++i)
        if (keep(ratings[i])) out.moves[kept++] = out.moves[i];
    out.count = kept;

    std::sort(out.moves.begin(), out.moves.begin() + out.count, [](const RatedMove& a, const RatedMove& b) {
        return a.score > b.score || (a.score == b.score && a.index < b.index);
    });
    out.count = std::min(out.count, width);
}
