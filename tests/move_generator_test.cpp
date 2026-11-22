#include "ai/move_generator.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <random>

#include "core/rules.hpp"
#include "test_helpers.hpp"

// Which moves the search looks at: forced answers first, then the best-rated ones.

namespace {

constexpr int B = SearchBoard::BLACK, W = SearchBoard::WHITE;
constexpr int ALL = Gomoku::CELL_COUNT;

int at(int x, int y) { return SearchBoard::indexOf({x, y}); }

SearchBoard boardWith(std::initializer_list<Position> black, std::initializer_list<Position> white) {
    Board board;
    place(board, Player::BLACK, black);
    place(board, Player::WHITE, white);
    return SearchBoard(board);
}

MoveList generate(const SearchBoard& board, int color, int width = ALL, bool capturesOnly = false) {
    MoveList moves;
    generateMoves(board, color, width, false, capturesOnly, moves);
    return moves;
}

bool contains(const MoveList& moves, int index) {
    return std::any_of(moves.begin(), moves.end(), [&](const RatedMove& m) { return m.index == index; });
}

}  // namespace

TEST(MoveGeneratorTest, RatesWhatAMoveDoes) {
    const SearchBoard board = boardWith({{5, 9}, {6, 9}, {7, 9}, {8, 9}}, {{4, 9}, {5, 5}, {6, 5}, {7, 5}});

    EXPECT_TRUE(rateMove(board, at(9, 9), B).wins);
    EXPECT_TRUE(rateMove(board, at(9, 9), W).blocksFive);
    EXPECT_TRUE(rateMove(board, at(8, 5), W).makesFour);
    EXPECT_TRUE(rateMove(board, at(8, 5), B).blocksOpenFour);
    EXPECT_FALSE(rateMove(board, at(12, 12), B).wins);
}

TEST(MoveGeneratorTest, AWinningMoveIsTheOnlyOne) {
    const SearchBoard board = boardWith({{5, 9}, {6, 9}, {7, 9}, {8, 9}}, {{4, 9}, {5, 10}});
    const MoveList moves = generate(board, B);

    ASSERT_EQ(moves.count, 1);
    EXPECT_EQ(moves.moves[0].index, at(9, 9));
}

TEST(MoveGeneratorTest, AgainstAFourOnlyBlocksAndCaptures) {
    // White is one stone from a five at (9,9); Black can also capture the pair (10,5)-(11,5).
    const SearchBoard board = boardWith({{4, 9}, {9, 5}}, {{5, 9}, {6, 9}, {7, 9}, {8, 9}, {10, 5}, {11, 5}});
    const MoveList moves = generate(board, B);

    ASSERT_EQ(moves.count, 2);
    EXPECT_EQ(moves.moves[0].index, at(9, 9));
    EXPECT_EQ(moves.moves[1].index, at(12, 5));
}

TEST(MoveGeneratorTest, AgainstAnOpenThreeOnlyTheAnswersThatMatter) {
    const SearchBoard board = boardWith({{2, 2}, {3, 3}}, {{7, 9}, {8, 9}, {9, 9}});
    const MoveList moves = generate(board, B);

    EXPECT_EQ(moves.count, 4);  // either side of the three, next to it or one cell away
    for (int x : {5, 6, 10, 11}) EXPECT_TRUE(contains(moves, at(x, 9)));
}

TEST(MoveGeneratorTest, CapturesOnlyWhenAFiveMustBeBroken) {
    const SearchBoard board = boardWith({{5, 9}, {6, 9}, {7, 9}, {8, 9}, {9, 9}, {7, 10}}, {{7, 8}});
    const MoveList moves = generate(board, W, ALL, true);

    ASSERT_EQ(moves.count, 1);
    EXPECT_EQ(moves.moves[0].index, at(7, 11));
}

TEST(MoveGeneratorTest, QuietPosition_BestFirstAndAtMostWidth) {
    const SearchBoard board = boardWith({{9, 9}, {10, 9}}, {{9, 10}});
    const MoveList moves = generate(board, B, 5);

    ASSERT_EQ(moves.count, 5);
    for (int i = 1; i < moves.count; ++i) EXPECT_GE(moves.moves[i - 1].score, moves.moves[i].score);
    EXPECT_TRUE(contains(moves, at(8, 9)) || contains(moves, at(11, 9)));  // extends the pair
}

// With 8 stones already lost, aligning five can lose to a capture: other moves stay in the list.
TEST(MoveGeneratorTest, AWinIsNotForcedWhenACaptureCouldAnswerIt) {
    Board raw;
    raw.addCaptures(Player::WHITE, 8);
    place(raw, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    place(raw, Player::WHITE, {{4, 9}});
    const MoveList moves = generate(SearchBoard(raw), B);

    EXPECT_GT(moves.count, 1);
    EXPECT_EQ(moves.moves[0].index, at(9, 9));
}

TEST(MoveGeneratorTest, AdjacentOnlyLooksAtFewerCells) {
    const SearchBoard board = boardWith({{9, 9}}, {});
    MoveList wide, narrow;
    generateMoves(board, W, ALL, false, false, wide);
    generateMoves(board, W, ALL, true, false, narrow);

    EXPECT_EQ(wide.count, 24);
    EXPECT_EQ(narrow.count, 8);
}

TEST(MoveGeneratorTest, LeavesOutADoubleThree) {
    const SearchBoard board = boardWith({{7, 9}, {8, 9}, {9, 7}, {9, 8}}, {});  // (9,9): double-three for Black

    EXPECT_FALSE(contains(generate(board, B), at(9, 9)));
    EXPECT_TRUE(contains(generate(board, W), at(9, 9)));  // not for White
}

// On random positions, every generated move is one the rules of the game accept,
// and the AI's board agrees with the game on what a double-three is.
TEST(MoveGeneratorTest, OnlyGeneratesLegalMoves) {
    std::mt19937 random(7);
    for (int game = 0; game < 200; ++game) {
        Board board;
        for (int i = 0; i < 30; ++i) {
            const Position pos{static_cast<int>(random() % 9) + 5, static_cast<int>(random() % 9) + 5};
            board.setCell(pos, random() % 3 == 0 ? Cell::WHITE : Cell::BLACK);
        }
        const SearchBoard search(board);
        for (Player player : {Player::BLACK, Player::WHITE}) {
            const int color = SearchBoard::colorOf(player);
            for (const RatedMove& move : generate(search, color))
                ASSERT_EQ(Rules::checkMove(board, SearchBoard::positionOf(move.index), player), MoveFailReason::NONE);
            for (Position pos : ALL_POSITIONS)
                if (board.getCell(pos) == Cell::EMPTY)
                    ASSERT_EQ(search.isDoubleThree(SearchBoard::indexOf(pos), color),
                              Rules::isDoubleThree(board, pos, player));
        }
    }
}
