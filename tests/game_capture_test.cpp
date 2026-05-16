#include <gtest/gtest.h>

#include "core/game.hpp"

// Helpers: use getBoard().placeStone() to set up positions without going through
// game rule validation, then call makeMove() for the move under test.

class GameCaptureTest : public ::testing::Test {
protected:
    Game game;
};

// B(0,9) W(1,9) W(2,9) → B places at (3,9): flanks the pair from the right.
// detectCaptures: direction(-1,0) from (3,9): p1=(2,9)=W, p2=(1,9)=W, p3=(0,9)=B → capture.
TEST_F(GameCaptureTest, HorizontalCapture) {
    game.getBoard().placeStone({0, 9}, Player::BLACK);
    game.getBoard().placeStone({1, 9}, Player::WHITE);
    game.getBoard().placeStone({2, 9}, Player::WHITE);

    auto result = game.makeMove({3, 9});

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({1, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({2, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getBlackCaptures(), 2);
}

TEST_F(GameCaptureTest, VerticalCapture) {
    game.getBoard().placeStone({9, 0}, Player::BLACK);
    game.getBoard().placeStone({9, 1}, Player::WHITE);
    game.getBoard().placeStone({9, 2}, Player::WHITE);

    auto result = game.makeMove({9, 3});

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({9, 1}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({9, 2}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getBlackCaptures(), 2);
}

TEST_F(GameCaptureTest, DiagonalCapture_TopLeftBottomRight) {
    game.getBoard().placeStone({0, 0}, Player::BLACK);
    game.getBoard().placeStone({1, 1}, Player::WHITE);
    game.getBoard().placeStone({2, 2}, Player::WHITE);

    auto result = game.makeMove({3, 3});

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({1, 1}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({2, 2}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getBlackCaptures(), 2);
}

TEST_F(GameCaptureTest, DiagonalCapture_TopRightBottomLeft) {
    game.getBoard().placeStone({3, 0}, Player::BLACK);
    game.getBoard().placeStone({2, 1}, Player::WHITE);
    game.getBoard().placeStone({1, 2}, Player::WHITE);

    auto result = game.makeMove({0, 3});

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({2, 1}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({1, 2}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getBlackCaptures(), 2);
}

// A single move flanks two separate opponent pairs simultaneously (two directions).
// Vertical pair: B(9,6) W(9,7) W(9,8). Horizontal pair: B(12,9) W(10,9) W(11,9).
// B places at (9,9): captures both pairs in the same move.
TEST_F(GameCaptureTest, SimultaneousCaptureTwoDirections) {
    game.getBoard().placeStone({9, 6}, Player::BLACK);
    game.getBoard().placeStone({9, 7}, Player::WHITE);
    game.getBoard().placeStone({9, 8}, Player::WHITE);
    game.getBoard().placeStone({12, 9}, Player::BLACK);
    game.getBoard().placeStone({10, 9}, Player::WHITE);
    game.getBoard().placeStone({11, 9}, Player::WHITE);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({9, 7}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({9, 8}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({10, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({11, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getBlackCaptures(), 4);
}

// Only exactly 2 opponent stones can be captured — flanking 3 is not a capture.
// B(0,9) W(1,9) W(2,9) W(3,9), B plays (4,9): three adjacent W stones → no capture.
TEST_F(GameCaptureTest, NoCaptureForThreeOpponentStones) {
    game.getBoard().placeStone({0, 9}, Player::BLACK);
    game.getBoard().placeStone({1, 9}, Player::WHITE);
    game.getBoard().placeStone({2, 9}, Player::WHITE);
    game.getBoard().placeStone({3, 9}, Player::WHITE);

    auto result = game.makeMove({4, 9});

    EXPECT_TRUE(result.success);
    EXPECT_FALSE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getBlackCaptures(), 0);
}

// Only exactly 1 opponent stone — not a capture.
TEST_F(GameCaptureTest, NoCaptureForSingleOpponentStone) {
    game.getBoard().placeStone({0, 9}, Player::BLACK);
    game.getBoard().placeStone({1, 9}, Player::WHITE);

    auto result = game.makeMove({2, 9});

    EXPECT_TRUE(result.success);
    EXPECT_FALSE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getBlackCaptures(), 0);
}

// Placing between two opponent stones is safe — capture is not retroactive.
// W(7,9) _ W(9,9): B plays (8,9), flanked by two W stones but not captured.
TEST_F(GameCaptureTest, MoveIntoFlankedPosition_IsSafe) {
    game.getBoard().placeStone({7, 9}, Player::WHITE);
    game.getBoard().placeStone({9, 9}, Player::WHITE);

    auto result = game.makeMove({8, 9});

    EXPECT_TRUE(result.success);
    EXPECT_FALSE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({8, 9}), Cell::BLACK);
}

// Capture is not triggered retroactively when placing a flanking stone on the OTHER side.
// W(7,9) B(8,9): W plays (9,9). From W's perspective this flanks nothing — B(8,9) is only one stone.
TEST_F(GameCaptureTest, CaptureIsNotRetroactive) {
    game.getBoard().placeStone({7, 9}, Player::WHITE);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    // It is W's turn now
    game.getBoard().switchPlayer();

    auto result = game.makeMove({9, 9});  // W places

    EXPECT_TRUE(result.success);
    EXPECT_FALSE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({8, 9}), Cell::BLACK);  // B stone survives
}

// After B captures 2 W stones, W can also capture 2 B stones on its turn.
TEST_F(GameCaptureTest, BothPlayersCanCapture) {
    // B captures W pair
    game.getBoard().placeStone({0, 9}, Player::BLACK);
    game.getBoard().placeStone({1, 9}, Player::WHITE);
    game.getBoard().placeStone({2, 9}, Player::WHITE);
    game.makeMove({3, 9});  // B captures → blackCaptures=2, now W's turn

    EXPECT_EQ(game.getBoard().getBlackCaptures(), 2);

    // Set up W capturing B pair
    game.getBoard().placeStone({0, 5}, Player::WHITE);
    game.getBoard().placeStone({1, 5}, Player::BLACK);
    game.getBoard().placeStone({2, 5}, Player::BLACK);
    auto result = game.makeMove({3, 5});  // W captures → whiteCaptures=2

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getWhiteCaptures(), 2);
}

// Reaching 10 captured opponent stones (5 pairs) wins immediately.
TEST_F(GameCaptureTest, CaptureWinAt10Stones) {
    game.getBoard().setCaptures(Player::BLACK, 8);  // 4 pairs already captured

    game.getBoard().placeStone({0, 9}, Player::BLACK);
    game.getBoard().placeStone({1, 9}, Player::WHITE);
    game.getBoard().placeStone({2, 9}, Player::WHITE);

    auto result = game.makeMove({3, 9});  // captures 2 more → total 10

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getBlackCaptures(), 10);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_TRUE(game.getWinInfo()->byCaptureWin);
}

TEST_F(GameCaptureTest, WhiteCaptureWinAt10Stones) {
    game.getBoard().setCaptures(Player::WHITE, 8);
    game.getBoard().switchPlayer();  // make it W's turn

    game.getBoard().placeStone({0, 9}, Player::WHITE);
    game.getBoard().placeStone({1, 9}, Player::BLACK);
    game.getBoard().placeStone({2, 9}, Player::BLACK);

    auto result = game.makeMove({3, 9});  // W captures 2 more → 10

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::WHITE_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_TRUE(game.getWinInfo()->byCaptureWin);
}

// 8 captures (4 pairs) are not enough for a win — threshold is 10.
// Captures come in pairs of 2, so 8 is the last reachable count below the threshold.
TEST_F(GameCaptureTest, EightCaptures_NoWin) {
    game.getBoard().setCaptures(Player::BLACK, 6);  // 3 pairs already

    game.getBoard().placeStone({0, 9}, Player::BLACK);
    game.getBoard().placeStone({1, 9}, Player::WHITE);
    game.getBoard().placeStone({2, 9}, Player::WHITE);
    game.makeMove({3, 9});  // +2 → total 8

    EXPECT_EQ(game.getBoard().getBlackCaptures(), 8);
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
}
