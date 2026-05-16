#include <gtest/gtest.h>

#include "core/game.hpp"

class GameValidityTest : public ::testing::Test {
protected:
    Game game;
};

// --- makeMove rejections ---

TEST_F(GameValidityTest, OutOfBounds_NegativeX) {
    auto r = game.makeMove({-1, 9});
    EXPECT_FALSE(r.success);
    EXPECT_EQ(r.failReason, MoveFailReason::OUT_OF_BOUNDS);
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
}

TEST_F(GameValidityTest, OutOfBounds_NegativeY) {
    auto r = game.makeMove({9, -1});
    EXPECT_FALSE(r.success);
    EXPECT_EQ(r.failReason, MoveFailReason::OUT_OF_BOUNDS);
}

TEST_F(GameValidityTest, OutOfBounds_TooLargeX) {
    auto r = game.makeMove({19, 9});
    EXPECT_FALSE(r.success);
    EXPECT_EQ(r.failReason, MoveFailReason::OUT_OF_BOUNDS);
}

TEST_F(GameValidityTest, OutOfBounds_TooLargeY) {
    auto r = game.makeMove({9, 19});
    EXPECT_FALSE(r.success);
    EXPECT_EQ(r.failReason, MoveFailReason::OUT_OF_BOUNDS);
}

TEST_F(GameValidityTest, Occupied_SameCell) {
    game.makeMove({9, 9});  // B
    game.makeMove({9, 0});  // W — now it's B's turn

    auto r = game.makeMove({9, 9});  // B tries occupied cell
    EXPECT_FALSE(r.success);
    EXPECT_EQ(r.failReason, MoveFailReason::OCCUPIED);
}

TEST_F(GameValidityTest, LegalMove_EmptyBoard) {
    auto r = game.makeMove({9, 9});

    EXPECT_TRUE(r.success);
    EXPECT_EQ(r.failReason, MoveFailReason::NONE);
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::BLACK);
}

// A failed move does not switch the current player.
TEST_F(GameValidityTest, FailedMove_DoesNotSwitchPlayer) {
    EXPECT_EQ(game.getBoard().getCurrentPlayer(), Player::BLACK);

    game.makeMove({-1, 0});  // out of bounds

    EXPECT_EQ(game.getBoard().getCurrentPlayer(), Player::BLACK);
}

// A failed move does not increment the move count.
TEST_F(GameValidityTest, FailedMove_DoesNotIncrementMoveCount) {
    game.makeMove({-1, 0});  // out of bounds
    EXPECT_EQ(game.getBoard().getMoveCount(), 0);

    game.makeMove({9, 9});  // occupied after being placed... wait, board empty. This succeeds.
    EXPECT_EQ(game.getBoard().getMoveCount(), 1);

    game.makeMove({9, 9});                         // occupied now
    EXPECT_EQ(game.getBoard().getMoveCount(), 1);  // still 1
}

// --- checkMoveValidity (const query, does not change state) ---

TEST_F(GameValidityTest, CheckValidity_OutOfBounds) {
    EXPECT_EQ(game.checkMoveValidity({-1, 9}), MoveFailReason::OUT_OF_BOUNDS);
    EXPECT_EQ(game.checkMoveValidity({9, -1}), MoveFailReason::OUT_OF_BOUNDS);
    EXPECT_EQ(game.checkMoveValidity({19, 9}), MoveFailReason::OUT_OF_BOUNDS);
    EXPECT_EQ(game.checkMoveValidity({9, 19}), MoveFailReason::OUT_OF_BOUNDS);
}

TEST_F(GameValidityTest, CheckValidity_Occupied) {
    game.getBoard().placeStone({9, 9}, Player::BLACK);
    EXPECT_EQ(game.checkMoveValidity({9, 9}), MoveFailReason::OCCUPIED);
}

TEST_F(GameValidityTest, CheckValidity_DoubleThree) {
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.getBoard().placeStone({9, 7}, Player::BLACK);
    game.getBoard().placeStone({9, 8}, Player::BLACK);

    EXPECT_EQ(game.checkMoveValidity({9, 9}), MoveFailReason::DOUBLE_THREE);
}

TEST_F(GameValidityTest, CheckValidity_Legal) { EXPECT_EQ(game.checkMoveValidity({9, 9}), MoveFailReason::NONE); }

// checkMoveValidity must not leave side-effects (board unchanged, player unchanged).
TEST_F(GameValidityTest, CheckValidity_IsNonDestructive) {
    game.getBoard().placeStone({7, 9}, Player::BLACK);

    EXPECT_EQ(game.checkMoveValidity({9, 9}), MoveFailReason::NONE);

    // Board state must be exactly as before the call
    EXPECT_EQ(game.getBoard().getMoveCount(), 1);
    EXPECT_EQ(game.getBoard().getCurrentPlayer(), Player::BLACK);
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);
}
