#include <gtest/gtest.h>

#include "core/game.hpp"
#include "test_helpers.hpp"

// Double-three rule: a move that creates two free-threes at once is forbidden,
// unless the same move also captures a pair.
//
// A free-three is three stones that one more stone turns into an open four (.XXXX.),
// i.e. a four with an empty cell at both ends. Typical shapes: .XXX.   .XX.X.   .X.XX.

class GameDoubleThreeTest : public ::testing::Test {
protected:
    Board board;
};

// Horizontal .XX[X]. and vertical .XX[X]. through (9,9).
TEST_F(GameDoubleThreeTest, TwoStraightFreeThrees_Rejected) {
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {9, 7}, {9, 8}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.success());
    EXPECT_EQ(result.failReason, MoveFailReason::DOUBLE_THREE);
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);
}

TEST_F(GameDoubleThreeTest, HorizontalAndDiagonal_Rejected) {
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {7, 7}, {8, 8}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.success());
    EXPECT_EQ(result.failReason, MoveFailReason::DOUBLE_THREE);
}

// Horizontal split three .X[X].X. plus vertical .XX[X].
TEST_F(GameDoubleThreeTest, SplitThreeXX_X_PlusStraight_Rejected) {
    place(board, Player::BLACK, {{8, 9}, {11, 9}, {9, 7}, {9, 8}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.success());
    EXPECT_EQ(result.failReason, MoveFailReason::DOUBLE_THREE);
}

// Horizontal split three .X.[X]X. plus vertical .XX[X].
TEST_F(GameDoubleThreeTest, SplitThreeX_XX_PlusStraight_Rejected) {
    place(board, Player::BLACK, {{7, 9}, {10, 9}, {9, 7}, {9, 8}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.success());
    EXPECT_EQ(result.failReason, MoveFailReason::DOUBLE_THREE);
}

TEST_F(GameDoubleThreeTest, OneFreeThree_Allowed) {
    place(board, Player::BLACK, {{7, 9}, {8, 9}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success());
}

// The double-three is allowed because the same move captures W(10,10) W(11,11).
TEST_F(GameDoubleThreeTest, DoubleThreeWithCapture_Allowed) {
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {9, 7}, {9, 8}, {12, 12}});
    place(board, Player::WHITE, {{10, 10}, {11, 11}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success());
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({10, 10}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({11, 11}), Cell::EMPTY);
}

// .XX[X]| against the right edge: the four can never be open, so it is not a free-three.
// Together with a vertical free-three, the move stays legal.
TEST_F(GameDoubleThreeTest, EdgeBlocksFreeThree_Allowed) {
    place(board, Player::BLACK, {{16, 9}, {17, 9}, {18, 7}, {18, 8}});
    Game game(board);

    auto result = game.makeMove({18, 9});

    EXPECT_TRUE(result.success());
}

// .XX[X]O: the white stone blocks the horizontal three; only the vertical one is free.
TEST_F(GameDoubleThreeTest, OpponentStoneBlocksFreeThree_Allowed) {
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {9, 7}, {9, 8}});
    place(board, Player::WHITE, {{10, 9}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success());
}

// O.XX[X].O: blocked one cell away on both sides. Any fourth stone gives a four with
// a blocked end, so this is not a free-three; only the vertical one counts.
TEST_F(GameDoubleThreeTest, ThreeBlockedAtDistanceOne_IsNotFree) {
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {9, 7}, {9, 8}});
    place(board, Player::WHITE, {{5, 9}, {11, 9}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success());
}

// O.XX[X]..: blocked on one side only, still free (.XXXX. after playing on the right).
TEST_F(GameDoubleThreeTest, ThreeBlockedOnOneSideOnly_IsStillFree) {
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {9, 7}, {9, 8}});
    place(board, Player::WHITE, {{5, 9}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.success());
    EXPECT_EQ(result.failReason, MoveFailReason::DOUBLE_THREE);
}

// XXXX[X] wins horizontally; only the vertical three is free, so the move is legal.
TEST_F(GameDoubleThreeTest, FiveIsNotAFreeThree) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}, {9, 7}, {9, 8}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success());
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}
